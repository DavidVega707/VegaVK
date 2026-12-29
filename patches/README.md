# Patch Series Index

Patches are grouped chronologically by VegaVK release line. Full source branches live in [`DavidVega707/mali-panvk`](https://github.com/DavidVega707/mali-panvk).

| Folder | Release Line | Contents |
| :--- | :--- | :--- |
| [`v1.0.5-v1.0.6/`](v1.0.5-v1.0.6/) | `v1.0.5` – `v1.0.6` | `0001`–`0006`: baseline bring-up, utrace revert, EDS3 polygon mode, ASTC encoders. |
| [`v1.1.0-v1.2.2/`](v1.1.0-v1.2.2/) | `v1.1.0` – `v1.2.2` | `0007`–`0019`: dynamic states, `shaderObject`, `shaderFloat64`, `depthBounds`, inherited queries, `stack_calls`, `fpow`, cache limits. |
| [`v1.2.3-exp/`](v1.2.3-exp/) | `v1.2.3-exp` | `0020`–`0024`: `kbase` zero-pump, direct wait, wake efd cooldown, doorbell fast-path, zero-alloc submit, CSF priority. |
| [`v1.2.4/`](v1.2.4/) | `v1.2.4` | `01`–`04`: `r1` fix, JimVulkan r11, Eden/Mesa 26.3.2 backports, RAM-scaled heap & perf toggles. |
| [`v1.2.6/`](v1.2.6/) | `v1.2.6` | `01`–`03`: `rc1` conservative MRT/CSF/IDVS, `exp-sparse`, `exp-va`. |
| [`v1.2.7/`](v1.2.7/) | **`v1.2.7`** | `0001`–`0008`: full **`v1.2.7-rc12`** series on top of `v1.2.6-rc1`. |
| [`v1.2.7/exp-sparse8/`](v1.2.7/exp-sparse8/) | **`v1.2.7-exp-sparse8`** | `0001`–`0002`: `EXT_depth_bias_control.floatRepresentation` + `rc12` parity delta. |
| [`v1.3.0/`](v1.3.0/) | **`v1.3.0` / `v1.3.0-exp`** | `01`–`04`: Capa 1 P0 stability, Capa 2A CPU/VRAM/CSF (+ `0028` 64 KiB sparse fix), Capa 2C `PANVK_TLS_SPARSE`, Capa 3A C compiler (+ `0033` DAG leak fix). |
| [`v1.4/`](v1.4/) | **`v1.4`** | `01-vegavk-v1.4-from-v1.3.0-exp.patch`: `ER2` tessellation scratch + indexed pull, `ACE-Lite` coherent pools, per-layer CRC invalidate, `BC → ASTC` compact, safe `PANVK_BC_LAZY_POST=0`, opt-in `ER3` sync knobs. |
| [`v1.4.1/`](v1.4.1/) | **`v1.4.1`** | `01-vegavk-v1.4.1-from-v1.4.patch`: `vkd3d_heap` fork guards, `shader_arith` integer `RelaxedPrecision`, `draw_params` 8-bit/indexed pull, `Mali-*` `deviceName`, `PANVK_HDR_LAYOUT`, `BC2/3/7 -> ASTC` 0-TLS/0-spill opts, Valhall v12 `rc9` (`bi_ra.c` / `bi_lower_spill.c`). |
| [`v1.4.5/`](v1.4.5/) | **`v1.4.5`** | `0001-vegavk-v1.4.5-universal-csf.patch`: Universal CSF v10-v14, Valhall flow scheduling, bitwise/UBO overlap, untouched MRT store skip, Early-Z discard tracking, FPK unlock, `A2B10G10R10` FP16 export, `maxVertexInputAttributes=32`. |
| [`v1.4.6/`](v1.4.6/) | **`v1.4.6`** | `0001-vegavk-v1.4.6-quick-wins.patch`: `0028` FPK `any_dest_read`, `0097` pre-`bi_lower_spill` liveness, `0098` `copy_deref` release fix, `0087` v14 128 KiB `geom_buf`, `!47685` render-node guard. |

## Modular Rebase Stack (`01`–`06`)

For rebasing onto upstream Mesa `main` (see [`../sources.lock`](../sources.lock) and [`apply-stack.sh`](apply-stack.sh)):

| Layer | Scope |
| :--- | :--- |
| [`01-kbase-android/`](01-kbase-android/) | Android `mali_kbase` r49 backend, device enumeration, WSI/gralloc, 16 KiB ELF alignment. |
| [`02-csf-sync-memory/`](02-csf-sync-memory/) | CSF sync/queue fast-paths, coherent pools, `PANVK_TLS_SPARSE`, CRC invalidation, v14 `geom_buf`. |
| [`03-vulkan-features-compat/`](03-vulkan-features-compat/) | Vulkan extensions, FPK guards, format exports, app compatibility fixes. |
| [`04-compiler-c-valhall/`](04-compiler-c-valhall/) | Bifrost/Valhall C compiler (`-Dpanfrost-rust=false`) and shared NIR passes. |
| [`05-compiler-kraid-rust/`](05-compiler-kraid-rust/) | Kraid Rust (`-Dpanfrost-rust=true`) deltas on Mesa `main`. |
| [`06-optional-experimental/`](06-optional-experimental/) | Opt-in experimental toggles kept outside default builds. |
