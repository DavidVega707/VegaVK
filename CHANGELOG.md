# Changelog

All notable changes to **VegaVK** (`Mali-G720 MC7` / `MT6899` / `mali_kbase` r49).

## `v1.2.7` — 2026-12-24

Verified clean on **POCO X7 Pro** (Android 17, 35.7 °C): `0` compute hangs, `0` `scudo` warnings, `0` `exception 0xc3`, **FauxVkTest `90/90` & `5/5` steady scenes**.

- **`v1.2.7-rc12`** ([`775b625`](https://github.com/DavidVega707/mali-panvk/tree/v1.2.7-rc12)) — standard release.
- **`v1.2.7-exp-sparse8`** ([`2d35b79`](https://github.com/DavidVega707/mali-panvk/tree/v1.2.7-exp-sparse8)) — adds `kbase` sparse buffers / 2D images and `EXT_depth_bias_control.floatRepresentation`.

### Added / Changed
- Raised `MAX_VBS` (`maxVertexInputBindings`) from `16` to `32` on `PAN_ARCH >= 12` (`MAX_VS_ATTRIBS` kept at `16`).
- Added `PANVK_C3_DIAG=1` runtime gate (default **off**) for BO live/free diagnostics (`bo_live_list`, 8192-entry `bo_free` ring, `/proc/self/maps`, CSF state dump, pool labels).
- Raised `PANVK_TESS_HEAP_SIZE` to `320 MiB` (`64 MiB` poly heap + `256 MiB` arena) with dynamic non-GS index cap and `256`-patch chunking for large direct tessellated draws.
- Added VS/FS `shaderOutputViewportIndex` support with cached viewport table.

### Fixed
- **Compute shader hangs (`bifrost_compile.c`):** replaced $O(V^2)$ loop search in `bi_find_loop_blocks()` with reverse DFS filtered by dominance.
- **Allocator exhaustion (`bi_liveness.c`):** hoisted leaked scratch bitset out of the worklist loop in `bi_compute_liveness_ssa()`.
- **Register allocator liveness (`bi_ra.c`, `compiler.h`):** replaced dense pull + `memcmp` with exact 64-byte chunked GEN/KILL dirty propagation (exit → entry worklist), single reusable `ra_live_slab` on `bi_context`, scratch reuse in `bi_compute_interference()` / `bi_lower_vector()`, and hoisted `bi_writemask` + `uint64_t` zero-skip in interference scanning.
- **GPU MMU `exception 0xc3` (`panvk_mempool.{c,h}`, `csf/panvk_vX_cmd_buffer.c`):** added 4 KiB zeroed guard tails in `cs_pool` and `desc_pool` (flushed once on alloc; `EndCommandBuffer()` flushes only `[0, transient_offset)` on active slab) and fixed the `info.size == 0` boundary in `panvk_pool_alloc_mem()`.
- **Multi-queue sync (`kbase_kmod.{c,h}`, `csf/panvk_vX_gpu_queue.c`):** accumulated `wait_mask` (OR) and `wait_target` (MAX per queue) across all waited pending CSF submissions.
- **Provoking vertex, GS/tess & GPL:** idempotent `FBD_POINTER` / provoking vertex clearing, disabled workgroup merging for VS-as-compute in GS/tess emulation, scalarized/aligned TCS global output stores, and isolated GPL FS viewport scissor lowering.
- **Mali-G1-Ultra (Issue #1):** confirmed `v1.2.6+` resolved SIGBUS, hangs, and OOM in Elden Native 0.30.

## `v1.2.6`

Conservative MRT compatibility, CSF state and IDVS cleanup, plus `exp-sparse` (`kbase` sparse buffers/2D images) and `exp-va`. See [`docs/v1.2.6/RELEASE_NOTES.md`](docs/v1.2.6/RELEASE_NOTES.md).

## `v1.2.4`

R1–R4 fixes: JimVulkan r11 placed map / `MEM_IMPORT_32` / BO pool cap / BC7→RGBA8, Mesa 26.3.2 backports, Eden compatibility toggles, RAM-scaled tiler heap, `PANVK_LAZY_INVAL`, and `PANVK_BIND_SKIP`. See [`docs/v1.2.4/gate_result.md`](docs/v1.2.4/gate_result.md).

## `v1.0.5` – `v1.2.3-exp`

Baseline MT6899 r49 bring-up, `EXT_shader_object`, `shaderFloat64`, conditional `depthBounds`, inherited queries, `stack_calls`, `fpow`, doorbell fast-path, and zero-alloc submit. See [`docs/history/history.md`](docs/history/history.md) and [`patches/README.md`](patches/README.md).
