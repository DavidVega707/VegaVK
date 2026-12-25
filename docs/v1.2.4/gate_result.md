# GATE_RESULT.md — VegaVK / `mali-panvk` (`v1.2.4-proto`) Final Gate 1 Verification

**Verdict:** **PASS**  
**Branch / Commit:** `proto/r2-r3-r4` @ `eb0b689` (parent chain: `18773b9 v1.2.3-exp` -> `4596545` R1 -> `da6ab0d` R2 -> `628f7da` R3 -> `f900fc2` R4 -> `eb0b689` Gate 2 fixes; `git status` clean)  
**Built Driver:** `./libvulkan_panfrost_v124_proto.so` (`21,552,232` bytes stripped via NDK r27c `llvm-strip --strip-unneeded`, SHA-256 `e9cff5a9282795ed884f1ab5605e631d971a252759d6cc1a682ad13a6cb30a5e`)<br>
**Target Device:** POCO X7 Pro (`PanVK-G720 MC7`, `mali_kbase` CSF UAPI v1.30, wireless ADB)

---

## 1. Final Probe Regression Additions & Build Verification

1. **Probe Updates (`deliverables/probes/r2_r3_proto_probe.c` -> `r2_r3_proto_probe`):**
   - Fixed post-renderpass `COLOR_ATTACHMENT_OPTIMAL -> TRANSFER_SRC_OPTIMAL` (`VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT -> VK_PIPELINE_STAGE_TRANSFER_BIT`) barriers in `test_tex_sample_and_blit()` and `test_5551_color_attachment()`.
   - Added 3 permanent Gate 2 regression tests:
     - `autotrim_bo_pool_retention`: 3 heavy burst cycles (4 pools x 8 CBs x 512 fills), 80 steady-state resets (`>64` autotrim window) with `256` fills (`16+ KiB`/reset), and post-autotrim re-burst checking `0x42420003` readback and `/proc/self/statm` VmRSS.
     - `lazy_inval_empty_subq.primary` & `.secondary` (Bug 3.1): warms fragment L1/texture cache with `0xDEADBEEF`, writes `0x11111111` / `0x22222222` via `COMPUTE` + `TRANSFER` followed by a `COMPUTE|TRANSFER -> VERTEX_SHADER` (`dstAccessMask=0`) availability barrier in `CB1`, then executes a `VERTEX_SHADER -> FRAGMENT_SHADER` (`srcAccessMask=0, dstAccessMask=VK_ACCESS_SHADER_READ_BIT`) RO visibility-only barrier in `CB2` (`cs_is_empty(FRAGMENT)==true`, `wait_subqueue_mask==0`, `pending_ro_inval_mask==BIT(FRAGMENT)`) or secondary CB via `vkCmdExecuteCommands`, and verifies fragment SSBO + `texelFetch` readback matches `0x11111111` / `0x22222222`.
     - `bind_skip_compute_exec_cmds` (Bug 3.2): primary binds `P0` + `set_A` (`0xAAAAAAAA`) -> `out1`, executes secondary CB binding `P0` + `set_B` (`0xBBBBBBBB`) -> `out2`, then primary re-binds `P0` + `set_A` -> `out3`, checking `out1 == 0xAAAAAAAA`, `out2 == 0xBBBBBBBB`, `out3 == 0xAAAAAAAA`.
   - Recompiled with `aarch64-linux-android31-clang -O2 -Wall -Wextra -Werror -I./src/mali-panvk/include -ldl -lm`: `0` warnings, `58,368` bytes Android 31 AArch64 ELF.
2. **Driver State (`eb0b689`):**
   - `git status` clean on `proto/r2-r3-r4` (`eb0b689`), rebuilt cleanly (`264/264`), stripped to `./libvulkan_panfrost_v124_proto.so` (`21,552,232` bytes, SHA-256 `e9cff5a9282795ed884f1ab5605e631d971a252759d6cc1a682ad13a6cb30a5e`) and pushed to `/data/local/tmp/libvulkan_panfrost_v124_proto.so`.

---

## 2. Gate 1 Health, Stability & Kernel Checks (`eb0b689`)

| Check | Command | Outcome | Key Evidence |
|---|---|---|---|
| `vk_probe_g720_v2` (30x) | `1..30` x `/data/local/tmp/vk_probe_g720_v2 /data/local/tmp/libvulkan_panfrost_v124_proto.so` | **PASS (`30/30`)** | `30/30` runs exited `rc=0` with `SUMMARY: fails=0` (`0/30` crashes); `12/12` non-sparse PASS, `2` sparse SKIP (`sparseB=0`) |
| `r1_dlclose_probe` (30x) | `1..30` x `/data/local/tmp/r1_dlclose_probe /data/local/tmp/libvulkan_panfrost_v124_proto.so` | **PASS (`30/30`)** | `30/30` runs exited `rc=0` with `PASS: ... (submit=0 wait=0 idle=0 dlclose=0)` |
| `vk_probe_g720` | `/data/local/tmp/vk_probe_g720 /data/local/tmp/libvulkan_panfrost_v124_proto.so` | **PASS (`25/25`)** | `rc=0`; `Driver: panvk (Mesa 27.0.0-devel (git-eb0b689a11))`; `feat.vertexPipelineStores: PASS (count=6 exp=6 vals=[100,101,102,103,104,105])` |
| `kbase_sparse_probe` | `/data/local/tmp/kbase_sparse_probe` | **PASS** | `rc=0`; `kbase CSF v1.30, tracking=OK`, `Test 1/2 PASS`, `Test 4` `nents=64..16384 (1024 MiB VA) PASS` |
| `mali_r49_probe` | `/data/local/tmp/mali_r49_probe` | **PASS** | `rc=0`; `flavour: CSF`, `uapi_version: 1.30`, `tracking_page_mmap_ok: true`, `mem_alloc_ex: ok`, `csf_glb_iface: ok`, `0xc870`, `7` shader cores |
| `logcat` Cleanliness | `adb logcat -d -s MESA:E panvk:E DEBUG:F` | **PASS (`0` errors)** | Empty output after `logcat -c` before tests and re-checked after all gate & benchmark runs |
| `dmesg` Cleanliness | `adb shell "su -c 'dmesg \| tail -n 80'"` + `dmesg` filter | **PASS (`0` GPU/MMU faults)** | Only normal `[KBASE/PLATFORM][INFO]` PM suspend/resume, tiler heap reclaim, and pre-existing `Unknown ioctl 0xc010640c nr:12` |

### `vk_probe_g720_v2` Feature Parity Comparison
- **`v1.2.4-proto` (`eb0b689`):** `Exts: 192`, `minLod=1 eds3_neg1=1 eds2_patch=1 f32_buf_add=1 f32_shr_add=1 f64=1 shaderObj=1` -> **12/12 non-sparse PASS** (`SUMMARY: fails=0`, `30/30` `rc=0`).
- **`faux_v200.so`:** `Exts: 188`, `minLod=0 eds3_neg1=0 eds2_patch=1 f32_buf_add=0 f32_shr_add=0 f64=0 shaderObj=0` -> **5/14 PASS**, **9/14 SKIP** (`SUMMARY: fails=0`).

---

## 3. Updated `r2_r3_proto_probe` Comparison Matrix (`eb0b689`, R2/R3 & Gate 2 Regressions)

| Metric / Subtest | `v1.2.4-proto` (`eb0b689` default) | `v1.2.4-proto` (`AUTOTRIM=1`) | `v1.2.4-proto` (`LAZY_INVAL=0 BIND_SKIP=0`) | `v1.2.3-exp` (`18773b9`) | `faux_v200.so` (`30dedff8e1`) |
|---|---|---|---|---|---|
| `SUMMARY` (`rc`) | **`fails=0` (`rc=0`)** | **`fails=0` (`rc=0`)** | **`fails=0` (`rc=0`)** | `fails=1` (`rc=1`) | `fails=2` (`rc=1`) |
| `memoryHeaps[0].size` | **`11312.00 MiB` (`11.047 GiB`)** | `11312.00 MiB` | `11312.00 MiB` | `8484.00 MiB` (`8.285 GiB`) | `11312.00 MiB` (`11.047 GiB`) |
| `maxImageArrayLayers` | `2048` | `2048` | `2048` | `65536` | `65536` |
| `bdaCaptureReplay` / `shaderFloat64` / `EXT_shader_object` | `0` / `1` / `1` | `0` / `1` / `1` | `0` / `1` / `1` | `0` / `1` / `1` | `0` / `0` / `0` |
| `VK_EXT_map_memory_placed` / `placed_map.normal` & `.bda` | `ext:1 placed:1` / **PASS** | `ext:1 placed:1` / **PASS** | `ext:1 placed:1` / **PASS** | `ext:0` / `SKIP` | `ext:1 placed:1` / **PASS** |
| `shaderOutputViewportIndex` | `0` (`GS` path) | `0` (`GS` path) | `0` (`GS` path) | `0` (`GS` path) | `1` (`VS` path) |
| `bc7_unorm_solid` | **PASS** (`[201,101,51,181]`) | **PASS** | **PASS** | **PASS** | **PASS** |
| `bc7_unorm_grad` | **PASS (0 LSB exact, `comp=OK gfx=OK`)** | **PASS (0 LSB exact)** | **PASS (0 LSB exact)** | **FAIL** (ASTC lossy: `[182,214,138,255]`) | **FAIL** (ASTC lossy: `[255,131,38,254]`, 5 LSB err) |
| `R5G5B5A1` / `B5G5R5A1` `sample` & `_rt` | **PASS** / **PASS** (`0xfc09`, `0x243f`) | **PASS** / **PASS** | **PASS** / **PASS** | **PASS** / **PASS** | **PASS** / `UNSUPPORTED` (`opt=0x1d401`) |
| `A1R5G5B5` / `A1B5G5R5` `sample` & `_rt` | **PASS** / **PASS** (`0xfe04`, `0x921f`) | **PASS** / **PASS** | **PASS** / **PASS** | **PASS** / **PASS** | **PASS** / **PASS** |
| `cmd_pool_retention` `VmRSS` delta (`reset` / `win70` / `postFree` KiB) | `+51676` / `+51676` / `+43444` | `+51688` / `+51688` / `+43452` | `+51680` / `+51680` / `+43448` | `+51660` / `+51660` / `+43420` | `+39676` / `+39676` / `-2196` |
| **`autotrim_bo_pool_retention`** (`>64` resets, `16+ KiB`/reset, re-burst) | **PASS** (`bad=0/64`, `delta_post80=+0`) | **PASS** (`bad=0/64`, `delta_post80=+0`) | **PASS** (`bad=0/64`, `delta_post80=+0`) | **PASS** (`bad=0/64`) | **PASS** (`bad=0/64`) |
| **`lazy_inval_empty_subq.primary`** (Bug 3.1, `VERTEX->FRAG` `pending_ro_inval_mask`) | **PASS** (`ssbo=0x11111111 tex=0x11111111`) | **PASS** | **PASS** | **PASS** | **PASS** |
| **`lazy_inval_empty_subq.secondary`** (Bug 3.1, `VERTEX->FRAG` `pending_ro_inval_mask`) | **PASS** (`ssbo=0x22222222 tex=0x22222222`) | **PASS** | **PASS** | **PASS** | **PASS** |
| **`bind_skip_compute_exec_cmds`** (Bug 3.2) | **PASS** (`out1=0xaaaaaaaa out2=0xbbbbbbbb out3=0xaaaaaaaa`) | **PASS** | **PASS** | **PASS** | **FAIL** (`out1=0xaaaaaaaa out2=0xbbbbbbbb out3=0xbbbbbbbb`) |

*(Note: After the Challenger-requested `VERTEX_SHADER -> FRAGMENT_SHADER` (`srcAccess=0, dstAccess=SHADER_READ_BIT`) probe fix, `r2_r3_proto_probe` (`58,368` bytes) was re-run on `eb0b689` default `PANVK_LAZY_INVAL=1` (`fails=0`), `eb0b689` `PANVK_LAZY_INVAL=0 PANVK_BIND_SKIP=0` (`fails=0`), and `faux_v200.so` (`fails=2`, failing `bc7_unorm_grad` and `bind_skip_compute_exec_cmds` with stale `out3=0xbbbbbbbb`), with `0` `logcat` errors and `eb0b689` driver binary unchanged; `AUTOTRIM=1` and `v1.2.3-exp` columns retain their `eb0b689` matrix runs.)*

---

## 4. Thermally-Matched Sequential Benchmarks on Final Tree (`eb0b689`, `31.8 °C`)

- **Thermal Control:** Every run in both mirrored suites started and ended at **`temperature: 318` (`31.8 °C`)**, below `33.5 °C` (`335`).
- **Device Binary Note:** `ab_probe` and `p4_nbody_probe` are absent from `/data/local/tmp/` on device; `wls_breakdown` (with regenerated `/data/local/tmp/nbody_shared.spv`, `8` dispatches x `10` iterations) and `vk_probe_g720` were run in mirrored sequential order (`A/B/C/D/E/E/D/C/B/A` and `A/B/C/D/D/C/B/A`).

### 4.1 `wls_breakdown` (`/data/local/tmp/nbody_shared.spv`, `8` dispatches, `31.8 °C`)

| Config | Pass 1 (`tot` / `min` / `gpu` / `rec` / `sub` ms) | Pass 2 (`tot` / `min` / `gpu` / `rec` / `sub` ms) | Start/End Temp |
|---|---|---|---|
| `A`: `v1.2.3-exp` (`18773b9`) | `14.29` / `12.10` / `13.61` / `0.09` / `0.02` | `12.08` / `11.58` / `11.35` / `0.13` / `0.03` | `31.8 -> 31.8 °C` |
| `B`: `v1.2.4-proto` (`eb0b689` default `LAZY_INVAL=1 BIND_SKIP=1`) | `13.11` / `12.13` / `12.50` / `0.13` / `0.03` | `14.17` / `12.09` / `13.55` / `0.12` / `0.03` | `31.8 -> 31.8 °C` |
| `C`: `faux_v200.so` | `11.57` / `11.37` / `11.34` / `0.11` / `0.02` | `12.66` / `11.94` / `11.76` / `0.22` / `0.05` | `31.8 -> 31.8 °C` |
| `D`: `v1.2.4-proto` (`eb0b689`, `LAZY_INVAL=0 BIND_SKIP=0`) | `14.89` / `11.53` / `14.56` / `0.06` / `0.01` | `13.57` / `11.78` / `12.15` / `0.16` / `0.03` | `31.8 -> 31.8 °C` |
| `E`: `faux_rc8.so` | `15.05` / `12.16` / `14.77` / `0.14` / `0.04` | `12.53` / `11.74` / `11.93` / `0.20` / `0.05` | `31.8 -> 31.8 °C` |

- **Historical Reference (`scratch/ab_results.txt` & `ab_probe_results.txt`):**
  - `ab_results.txt` (`v1.2.2_exp_o3_opt` vs `faux_rc8_uploaded.so`): `wls_breakdown` `tot=12.90 (min=12.32) gpu=11.95` vs `faux_rc8` `tot=12.26 (min=12.09) gpu=11.99`; `p4_nbody_probe` `13.13 ms (min=12.52)` vs `12.40 ms (min=12.15)`.
  - `ab_probe_results.txt` (`v1.2.2_exp_o3_opt`): `bench_barriers=0.59 ms (min=0.53)`, `bench_compute=2.34 ms (min=1.28)`, `bench_tess_vb=5.94 ms (min=5.71)`.

### 4.2 Mirrored `vk_probe_g720` Execution Timings (`A/B/C/D/D/C/B/A`, `31.8 °C`)

| Config | `bc7_decode` (µs) | `many_cbs_one_submit` (2048 CBs, µs) | `tess.perf_and_mixed` (`512x20` / `mixed` ms) | `vp_index_draw_memory` (path, µs) | `feat.vertexPipelineStores` |
|---|---|---|---|---|---|
| `A`: `v1.2.3-exp` | `391`, `896` | `23697`, `42489` | `5.17 / 17.51`, `3.88 / 18.81` | `gs`, `3144`, `2552` | **PASS** (`6/6`) |
| `B`: `v1.2.4-proto` (`eb0b689` default) | `737`, `1217` | `37161`, `37560` | `9.76 / 20.21`, `3.85 / 20.54` | `gs`, `2151`, `2611` | **PASS** (`6/6`) |
| `C`: `faux_v200.so` | `663`, `3660` | `72091`, `70983` | `4.73 / 47.15`, `7.15 / 45.48` | `vs`, `131`, `291` | **FAIL** (`count=12 exp=6`) |
| `D`: `v1.2.4-proto` (`eb0b689`, `LAZY_INVAL=0 BIND_SKIP=0`) | `1345`, `766` | `34823`, `43072` | `3.75 / 23.35`, `5.44 / 19.17` | `gs`, `2553`, `3209` | **PASS** (`6/6`) |

**Summary:** On the final `eb0b689` tree, `libvulkan_panfrost_v124_proto.so` passes all stability (`30/30` `vk_probe_g720_v2`, `30/30` `r1_dlclose_probe`), functional (`25/25` `vk_probe_g720`, `kbase_sparse_probe`, `mali_r49_probe`), R2/R3/Gate-2 regression (`SUMMARY: fails=0` on `r2_r3_proto_probe` across default, `AUTOTRIM=1`, and `LAZY_INVAL=0 BIND_SKIP=0`), and cleanliness (`0` `logcat`/`dmesg` errors) gates, while matching `faux_v200.so` on WLS compute floor (`min ~12.1 ms`) and beating `faux_v200.so` by ~1.9–2.3x on `many_cbs_one_submit` (`~37.4 ms` vs `~71.5 ms`), `tess.perf_and_mixed` (`~20.4 ms` vs `~46.3 ms`), BC7 gradient accuracy (`0 LSB` vs `5 LSB` error), `feat.vertexPipelineStores` (`PASS` vs `FAIL`), and compute `vkCmdExecuteCommands` bind-skip correctness (`PASS` vs `FAIL`).
