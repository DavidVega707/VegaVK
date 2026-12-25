# Changelog — VegaVK v1.2.7 (`rc12` & `exp-sparse8`)

**Target:** Arm Mali-G720 MC7 (`13b5:c8700010`, Valhall v12) · MediaTek MT6899 (POCO X7 Pro) · Android 17 ARM64 · `mali_kbase` r49 · Mesa 27.0-devel.

## Verified Builds

| Variant | Branch (`DavidVega707/mali-panvk`) | Commit | ZIP SHA-256 | `.so` SHA-256 |
| :--- | :--- | :--- | :--- | :--- |
| **`v1.2.7-rc12`** *(Recommended)* | [`v1.2.7-rc12`](https://github.com/DavidVega707/mali-panvk/tree/v1.2.7-rc12) | `775b625` | `952b98db6fe11d12dbeff38f00e2ab5a84a7bf4d220a88de218717d52525f826` | `1da28541e3a3a80f9a54ef3cfd18b019bc94049a876ad46dc57737541c7a7995` |
| **`v1.2.7-exp-sparse8`** *(Experimental)* | [`v1.2.7-exp-sparse8`](https://github.com/DavidVega707/mali-panvk/tree/v1.2.7-exp-sparse8) | `2d35b79` | `fd75b034ac6261c54379e369948ccb305887548bec49b3759c77e39537f22653` | `584a64a074192c8bc445948deff95fbfb7a9bb5eaa085c90ab63a0b80e7dc43a` |

**Verification summary (POCO X7 Pro, 35.7 °C):**
- **0** compute compiler hangs (`panvk_cs_hangs.txt` = 0 bytes)
- **0** `scudo` allocator warnings
- **0** `exception 0xc3` / `group fault`
- **FauxVkTest:** **`90 / 90`**, **5 / 5 steady scenes**
- **Mali-G1-Ultra (Issue #1):** confirmed that **`v1.2.6+` eliminated SIGBUS / hang / OOM** in **Elden Native 0.30**

---

## Changes from `rc5`/`exp-sparse4` → `rc12`/`exp-sparse8`

### 1. Compute Shader Compiler Hangs & `scudo` Churn Eliminated
- **`bifrost_compile.c` (`bi_find_loop_blocks()`):** replaced unconditional $O(V^2)$ `find_all_dominated_predecessors()` with an $O(	ext{loop edges})$ reverse DFS worklist filtered by dominance. Dropped BOTWRecompAndroid compute hangs from 9–14 to 1 and unlocked ~1,200 compute dispatches/2 s (`9 fps → 26–28 fps`).
- **`bi_liveness.c` (`bi_compute_liveness_ssa()`):** hoisted leaked per-iteration `ralloc_array` scratch bitset out of the worklist loop into a single `malloc`/`free`. Eliminated `scudo` exhaustion errors.
- **`bi_ra.c` + `compiler.h` (`bi_compute_liveness_ra()`, `bi_mark_interference()`, `bi_lower_vector()`):**
  - Restored exit → entry backward-wave worklist order (`push_tail` / `pop_tail` / `push_head`; fixed `rc11` LIFO/forward regression that caused 4–5 hangs and 7–8 `scudo` warnings).
  - Upgraded dense pull + `memcmp` liveness to exact **64-byte chunked GEN/KILL dirty-chunk propagation** with branchless `uint64_t` `or_bytes_changed()` (`3.8×–3.9×` faster on shader-like CFGs, `2.1×` faster even on worst-case random dense graphs, bit-identical across 500/500 random CFGs).
  - Added a single reusable `ra_live_slab` on `bi_context` (eliminating `2 × num_blocks` `rzalloc_array`/`ralloc_free` calls per pass and `scudo` fragmentation across `14224..65552`).
  - Reused single `live` scratch buffers in `bi_compute_interference()` and `bi_lower_vector()`.
  - Hoisted `bi_writemask` / `mov_coalesce` and skipped zero `uint64_t` words in `bi_mark_interference()` and `BI_OPCODE_BLEND` clobber loops.

### 2. GPU MMU `exception 0xc3` & Multi-Queue Sync Fixed
- **`kbase_kmod.{c,h}`, `csf/panvk_vX_gpu_queue.c`:** fixed multi-queue `wait_seq` by accumulating `wait_mask` (OR) and `wait_target[q]` (MAX per queue) across all waited pending CSF submissions instead of keeping only `max_seq`.
- **`panvk_mempool.{c,h}`, `csf/panvk_vX_cmd_buffer.c`:**
  - Added **4 KiB zeroed guard tails** to both `cs_pool` (`CS_NOP`) and `desc_pool` (`PANVK_BO_FLAG_WB_MMAP`, 64 KiB slabs + `big_bos`) — eliminates `dist=0x0` off-end `exception 0xc3` faults in `queue 0`.
  - Moved guard-tail flush into `panvk_pool_alloc_backing()` (flushed once on alloc) so `panvk_pool_flush_maps()` in `EndCommandBuffer()` only flushes `[0, transient_offset)` on the active slab.
  - Fixed `info.size == 0` edge case in `panvk_pool_alloc_mem()` so it never returns `offset == usable_sz`.
- **`kbase_kmod.c`:** gated full `c3diag` tracking (`bo_live_list`, 8192-entry `bo_free` ring, `/proc/self/maps`, CSF ring dump, pool `tag=%s`) behind **`PANVK_C3_DIAG=1`** (default **off** — zero lock/copy overhead in normal runs).

### 3. Vertex Input Bindings (`PAN_ARCH >= 12`)
- **`panvk_cmd_draw.h`, `csf/panvk_cmd_buffer.h`, `panvk_vX_physical_device.c`:** raised `MAX_VBS` (`maxVertexInputBindings`) from `16` to **`32`** on `PAN_ARCH >= 12` (keeping `maxVertexInputAttributes = MAX_VS_ATTRIBS = 16` so shader descriptor layouts stay untouched). Eliminates `binding 16 out of range` in BOTWRecompAndroid.

### 4. Preserved from `v1.2.7-rc5` / `exp-sparse4`
- Provoking vertex idempotent untag/clear (`906d34c`).
- Disabled workgroup merging for VS-as-compute in GS/tess emulation (`ccf36c8`).
- TCS global output store scalarization & alignment (`78758ca`).
- GPL isolated FS viewport scissor fix (`ddf940c`).
- `shaderOutputViewportIndex` VS/FS support with cached viewport table (`d9ba7f1`).
- `PANVK_TESS_HEAP_SIZE = 320 MiB`, dynamic non-GS index cap (`d3205c6`), and `256`-patch chunking (`60ef384` / `7ce7559`).
- **Experimental (`exp-sparse8` only):** `EXT_depth_bias_control.floatRepresentation` (`d9f3d87`) and `kbase` sparse buffers / 2D images.

---

## BOTWRecompAndroid A/B Root-Cause Summary (vs Stock Mali r49p1)

Measured on POCO X7 Pro (same open-world scene, ~1,420–1,660 tex, ~260k draws):
- **VegaVK `rc9-test` + `FEEDBACK_INPLACE=1` + `cached_before_coherent`:** `24.1–25.3 fps` (`+4–5 fps` over Faux123 `v2.1.0-beta-13` at `20.0–21.1 fps`, `-106 MB` GPU mem, `fbcopy = 0`).
- **Root cause of `+784 MB/2s` upload gap vs Stock r49p1:** `libmain.so` gates `maxwell_cb_window` (`CBP` in-place uniform patching) behind `vk_driver_is_mali()`. With `LARECOMP_CB_WINDOW=1`, upload dropped **`-84%`** (`1,001–1,125 → 183.4 MB/2s`, lower than Stock's `303.8 MB/2s`) with perfect visuals — proving the remaining `~10–12 ms/frame` vs Stock (`38.2 ms/f` vs `~25–28 ms/f` at `1600 tex`) is **pure GPU execution time** (target for **`v1.2.8`**, see [`UPSTREAM_PATCH_AUDIT_DIC2026.md`](UPSTREAM_PATCH_AUDIT_DIC2026.md)).
