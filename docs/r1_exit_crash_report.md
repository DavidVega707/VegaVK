# R1 Root-Cause & Fix Report (`mali-panvk` Heap Corruption / Exit Crashes)

## 1. Executive Summary
- **Defect:** Out-of-bounds `BITSET_SET` write in `bi_add_branch_compare_values()` (`src/panfrost/compiler/bifrost/bi_helper_invocations.c`) when compiling Bifrost/Valhall shaders with branch instructions whose operands are non-SSA `bi_index` values (`BI_INDEX_CONSTANT`, `BI_INDEX_FAU`, `BI_INDEX_REGISTER`).
- **Why Both Exit Crash Signatures Occurred:** Both `SIGABRT` (`invalid pthread_t 0x...1 passed to pthread_join` in `u_queue.c`) and `SIGBUS` (`BUS_ADRALN 0x...3`/`0x...f` in `__cxa_finalize+224` -> `/system/lib64/libui.so`) shared this **single root cause**. When `BITSET_SET(deps, value)` wrote bit 0 (`|= 1u`) out-of-bounds past the end of `deps` (Scudo 16-byte `ClassId=1` or 32-byte `ClassId=2` allocation), it set the LSB of an adjacent live Scudo chunk's pointer/vptr (`0x...8c40 -> 0x...8c41` on `util_queue->threads`, or `0x...018 -> 0x...019` on `libui.so`'s singleton vptr).
- **Why It Regressed in `v1.2.1` (`f485f18`):** Prior to `f485f18`, `bi_analyze_helper_requirements()` allocated `calloc(sizeof(BITSET_WORD), ctx->ssa_alloc)` (`32x` larger than needed), accidentally absorbing the OOB writes inside `deps`. Commit `f485f18` tightened the allocation to `calloc(sizeof(BITSET_WORD), BITSET_WORDS(ctx->ssa_alloc))`, exposing the pre-existing OOB `BITSET_SET` into adjacent Scudo heap chunks.
- **Fix Commit:** Branch `proto/r1-exit-fix` @ `4596545` (branched cleanly from `v1.2.3-exp` `18773b9`), touching only `src/panfrost/compiler/bifrost/bi_helper_invocations.c` (`r1_fix.patch`).
- **Post-Fix Verification:** `0/150` crashes across all verification suites (`30/30` post-commit `vk_probe_g720_v2`, plus `30/30` default, `30/30` `--destroy`, `30/30` `--dlclose`, `30/30` `MESA_SHADER_CACHE_DISABLE=true`, `25/25 PASS` on `vk_probe_g720`, and `0` `logcat` errors).

---

## 2. Prebuilt Binary Bisect Matrix (30 Runs Each on `POCO/rodin_global`)

| Release / Binary | Commit | `vk_probe_g720_v2` `SUMMARY: fails=0` | Exit Crashes | `rc` Distribution | Notes |
|---|---|---|---|---|---|
| `v1.0.6.5` (`PanVK-G720-mt6899-v1.0.6.5.zip`) | pre-`v1.1.1` | `0/30` (`fails=4`) | `0/30` | `{1: 30}` | `many_cmdbufs_4096`, `trig_sincos`, `fb_local_barrier_overdraw`, `depth_bounds` fail; no exit crash |
| `v1.1.1` (`libvulkan_v111.so`) | `v1.1.1` | `30/30` | `0/30` | `{0: 30}` | Clean |
| `v1.2.0` (`libvulkan_v120.so`) | `b240dce` | `30/30` | **`0/30`** | `{0: 30}` | Also `0/30` `--destroy`, `0/30` `--only=shader_object` (`0/120` total) |
| `v1.2.1` (`libvulkan_v121.so`) | `f485f18` | `30/30` | **`2/30`** | `{0: 28, 134: 1, 135: 1}` | **First failing release** (single commit `b240dce..f485f18`) |
| `v1.2.2-stable` (`libvulkan_v122_stable.so`) | `6659751` | `30/30` | **`3/30`** | `{0: 27, 134: 1, 135: 2}` | Fails both `SIGABRT (134)` and `SIGBUS (135)` |
| `v1.2.3-exp` (`libvulkan_panfrost_v123_exp.so`) | `18773b9` | `30/30` | **`1/30`** | `{0: 29, 135: 1}` | Baseline `1/30`; `--destroy` increases to `6/30` (`135: 5, 134: 1`) |

**Bisect Conclusion:** Regression starts cleanly at the single commit **`f485f18`** (`b240dce..f485f18`).

---

## 3. Subtest & Teardown Isolation (`vk_probe_g720_v2_iso`)

- **`v1.2.2-stable`:**
  - `--none` (init + exit, no tests): `0/30`
  - `--range=0-6`: `4/30` (`134: 3, 135: 1`)
  - `--range=7-13`: `0/30`
  - `--destroy`: `4/30` (`135: 3, 134: 1`)
  - `--dlclose`: `3/30` (`135: 1, 134: 2`)
  - `PANVK_CMD_POOL_AUTOTRIM=1`: `2/30` (`135: 2`)
  - `PANVK_LAZYFENCE_OFF=1`: `4/30` (`135: 3, 134: 1`)
  - `MESA_SHADER_CACHE_DISABLE=true`: `0/30`
  - Individual subtests `0..6`: `min_lod`, `neg1_to_1`, `patch_ctrl_pts`, `f32_atomic`, `f64_math`, `f64_torture` = `0/30` each; **`--only=shader_object` = `2/30` (`135: 2`)**.
- **`v1.2.3-exp`:**
  - `--destroy`: `6/30` (`135: 5, 134: 1`)
  - `--dlclose`: `3/30` (`135: 3`)
  - `--range=0-6 --destroy`: `1/30` (`135: 1`)
  - `--range=7-13 --destroy`: `4/30` (`135: 3, 134: 1`)
  - `MESA_SHADER_CACHE_DISABLE=true`: `5/30` (`134: 1, 135: 4`)
  - `MESA_SHADER_CACHE_DISABLE=true --destroy`: `4/30` (`134: 3, 135: 1`)

Notably, reverting `submit_mask`, `contains_timestamp_queries`, and `!cs_is_empty` in `panvk` (`1/30`), or reverting `kbase_kmod.c` direct-wait/pump (`2/30`), did not eliminate the crash.

---

## 4. Tombstone & Hardware Watchpoint Evidence

### 4.1 Tombstone Pattern (`+1` / LSB Bit-0 Corruption on Live Scudo Chunks)
- **`SIGBUS BUS_ADRALN` (`rc=135`):** `__cxa_finalize+224` (`blr x26` in `/apex/com.android.runtime/lib64/bionic/libc.so`) invoked a `/system/lib64/libui.so` global destructor passing `x0 = *(x22)` (a 16-byte Scudo `ClassId=1` chunk). Its vptr at `+0` had bit 0 set (`0x753c3ab018 -> 0x753c3ab019`, `0x7a4ed2e018 -> 0x7a4ed2e019`, `0x708fef83f0 -> 0x708fef83f1`, `0x7b0f36b3f0 -> 0x7b0f36b3f1`), causing `ldr x16, [x8, #24]; br x16` to fetch a misaligned PC ending in `...3`/`...f`.
- **`SIGABRT` (`rc=134`):** `util_queue_destroy` (at `0x4c6460` in `v1.2.3-exp`, reached from `vkDestroyInstance -> disk_cache_destroy` under `--destroy` or `atexit_handler` otherwise) called `thrd_join(queue->threads[i], NULL)`. `queue->threads` is a Scudo `ClassId=2` chunk whose `pthread_t` pointer had bit 0 set (`0x73ddb78c40 -> 0x73ddb78c41`, `0x7270378c40 -> 0x7270378c41`, `0x78e4f78c40 -> 0x78e4f78c41`, `0x6f9a9f8c40 -> 0x6f9a9f8c41`, `0x72583f8c40 -> 0x72583f8c41`), triggering Bionic abort: `invalid pthread_t 0x...1 passed to pthread_join`.

### 4.2 ARM64 Hardware Watchpoint Capture (`NT_ARM_HW_WATCH`)
Tracing `vk_probe_g720_v2_iso --destroy` with an ARM64 `NT_ARM_HW_WATCH` watchpoint (untagged VA `addr & 0x00ffffffffffffff`) on `queue->threads[0]` caught the exact corrupting write on Run 24 (resulting in `rc=134`, `invalid pthread_t 0x72583f8c41 passed to pthread_join`):
- **Watchpoint address:** `0xb4000072ebaf6110` (`queue->threads[0]`), immediately adjacent at `+0x20` to `x00 = 0xb4000072ebaf60f0` (`deps`, 32-byte Scudo `ClassId=2` buffer).
- **Trapped PC:** `0x72653603bc` (ELF offset `0x135c3bc` in `libvulkan_panfrost_r1_test.so`, inside `bi_analyze_helper_requirements` inlined `bi_add_branch_compare_values`).
- **Disassembly at `0x135c3bc`:**
  ```
  135c384: ldr x16, [x14, #0x18]    ; I->src
  135c388: ldr w17, [x16], #0x8     ; I->src[0].value
  ...
  135c3a0: str w17, [x0, x1]        ; BITSET_SET(deps, I->src[0].value)  [also trapped at 0x135c3a0]
  135c3a4: ldr w16, [x16]           ; I->src[1].value
  ...
  135c3b4: ldr w1, [x0, x17]        ; x0=deps, x17=0x20 -> loads 0x583f8c40
  135c3b8: orr w16, w16, w1         ; x16 = 0x583f8c41 (bit 0 set!)
  135c3bc: str w16, [x0, x17]       ; OOB write at deps + 0x20!
  ```
- **Call stack (`FP` backtrace symbolized with `llvm-addr2line`):**
  `bi_analyze_helper_requirements (bi_helper_invocations.c)` <- `bi_compile_variant (bifrost_compile.c)` <- `bifrost_compile_shader_nir (bifrost_nir.c)` <- `panvk_compile_nir (panvk_vX_shader.c)` <- `panvk_compile_shader` <- `panvk_compile_shaders` <- `vk_compile_shaders (vk_shader.c)` <- `vk_common_CreateShadersEXT (vk_shader.c)`.

---

## 5. Root Cause & Fix Explanation
In `src/panfrost/compiler/bifrost/bi_helper_invocations.c`:
1. `bi_add_branch_compare_values()` (`lines 100-130`) called `BITSET_SET(deps, I->src[0].value)` and `BITSET_SET(deps, I->src[1].value)` unconditionally on `BI_OPCODE_BRANCH*` instructions, without verifying `bi_is_ssa(I->src[k])` (`type == BI_INDEX_NORMAL`).
2. When a branch operand was `BI_INDEX_CONSTANT`, `BI_INDEX_FAU`, or `BI_INDEX_REGISTER` (such as a branch target/offset or folded constant `>= ctx->ssa_alloc`), `.value` exceeded `ctx->ssa_alloc` and `BITSET_SET` wrote out-of-bounds past `deps`.
3. Every other Bifrost pass (and lines 228/251 of `bi_helper_invocations.c` itself) guards bitset accesses with `bi_is_ssa()` / `bi_foreach_ssa_src()`.
4. **Fix (`4596545`):**
   - Guard `I->src[0]` and `I->src[1]` in `bi_add_branch_compare_values()` with `if (bi_is_ssa(...))`.
   - Use `bi_foreach_ssa_dest(I, d)` instead of `bi_foreach_dest(I, d)` in `bi_helper_block_update()` and `bi_analyze_helper_requirements()`.

---

## 6. Verification Logs (Post-Fix `libvulkan_panfrost_r1_fix.so`)
Built in `build-android-o3` (`ninja -j4`), stripped with NDK `llvm-strip --strip-unneeded`, and verified on device (`POCO/rodin_global`, `PanVK-G720 MC7`, `192.168.1.24:37471`, `Driver: panvk (Mesa 27.0.0-devel (git-4596545c47))`):

1. **Pre-commit full matrix (same `bi_helper_invocations.c` patch):**
   - `vk_probe_g720_v2 /data/local/tmp/libvulkan_panfrost_r1_fix.so` (30 runs): `runs=30/30 rc0=30/30 summary0=30/30 crashes=0 dist={0: 30}`
   - `vk_probe_g720_v2_iso ... --destroy` (30 runs): `runs=30/30 rc0=30/30 summary0=30/30 crashes=0 dist={0: 30}`
   - `vk_probe_g720_v2_iso ... --dlclose` (30 runs): `runs=30/30 rc0=30/30 summary0=30/30 crashes=0 dist={0: 30}`
   - `MESA_SHADER_CACHE_DISABLE=true vk_probe_g720_v2 ...` (30 runs): `runs=30/30 rc0=30/30 summary0=30/30 crashes=0 dist={0: 30}`
   - `vk_probe_g720`: `25/25 PASS`, `rc=0`
   - `logcat -d -s MESA:E panvk:E DEBUG:F`: `<EMPTY: 0 errors>`
2. **Post-commit rebuild verification (`4596545c47`):**
   - `vk_probe_g720_v2 /data/local/tmp/libvulkan_panfrost_r1_fix.so` (30 runs): `runs=30/30 rc0=30/30 summary0=30/30`
   - `vk_probe_g720 /data/local/tmp/libvulkan_panfrost_r1_fix.so`: `rc=0 passes=25 fails=0`
   - `logcat -d -s MESA:E panvk:E DEBUG:F`: `''` (`0` errors)
   - `git status`: clean on `proto/r1-exit-fix` (`4596545` on top of `18773b9`)
