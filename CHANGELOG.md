# Changelog

All notable changes to **VegaVK** (`Mali-G720 MC7` / `MT6899` / `mali_kbase` r49).

## `v1.4` — 2026-12-27

Universal CSF (`PAN_ARCH` `v10–v14`) release, built on `v1.3.0-exp` (`838ba5c`) → [`f9c7a76`](https://github.com/DavidVega707/mali-panvk/tree/v1.4). Pure C compiler (`KRAID_NINJA_HITS=0`), Vulkan `1.4.363`, stripped `ELF64 AArch64` with `4/4 PT_LOAD Align=0x4000` (16 KiB). See [`docs/v1.4_release_notes.md`](docs/v1.4_release_notes.md).

### Added / Changed
- **`ER2` tessellation scratch + indexed pull (default ON):** `PANVK_TESS_SCRATCH=1`, `PANVK_TESS_INDEXED=1`. Cuts tessellation VS records `393,417` (`100.7 MiB`) → `219` (`39 KiB`, `-99.95%`), raising Elden Native outdoors from `3.7–3.8 fps` (`227–228 ms` GPU) to **`8.2–8.5 fps` (`105.9–107.7 ms` GPU)** (`encoder draws 10.6–24.7 → 2.58–4.21 ms`, `the rest 21.2–21.5 → 2.1–3.5 ms`, `submit lock 50.7–70.3 → 1.1–2.0 ms`).
- **Coherency & compression defaults:** `PANVK_KBASE_COHERENT_POOLS=1` + `type 3 (0xf)` (`ACE-Lite`), `PANVK_TLS_SPARSE=1`, `PANVK_LAZY_INVAL=1`, `PANVK_BC7_COMPACT=1`, `PANVK_BC23_COMPACT=1`, per-layer CRC invalidate in `cmd_meta.c`.
- **Safe visual default:** `PANVK_BC_LAZY_POST=0` (opt-in `=1` for ~+5% FPS; avoids rare transient streaming square artifacts).
- **Opt-in `ER3` sync knobs (default OFF):** `PANVK_KBASE_PUMP_TRYLOCK`, `PANVK_KBASE_FAST_WAIT`, `PANVK_FAST_SUBMIT`.
- **Cross-game references:** Valhall Native (BOTW) `23.6–26.6 fps` (`rc8`/`rc9`), BOTWRecompAndroid `23.4–24.9 fps` (`rc4`, `0` hangs/`0xc3`), Elden Native 15-min hot run (`42 °C`, `1,087–1,114` draws): `6.0–6.5 fps`, `0` faults/hangs.

## `v1.3.0` — 2026-12-25

Universal CSF (`PAN_ARCH` `v10–v14`) release, branched cleanly from `v1.2.7-exp-sparse8` (`2d35b79`). Verified on **POCO X7 Pro** (Mali-G720 MC7 / MT6899 / `mali_kbase` r49 / Android 17): FauxVkTest **`0` failures** (`116` pass, `1` unsupported `wsi.present_wait`), `254/254` `MEM_ALIAS` sparse TLS checks, `0` driver errors/faults, and **16 KiB** (`0x4000`) `PT_LOAD` alignment. See [`docs/v1.3.0_release_notes.md`](docs/v1.3.0_release_notes.md).

- **`v1.3.0-stable`** ([`3efa8a4`](https://github.com/DavidVega707/mali-panvk/tree/v1.3.0-stable)) — recommended release (`PANVK_TLS_SPARSE=0`, `PANVK_WLS_DRAIN=0`).
- **`v1.3.0-exp`** ([`838ba5c`](https://github.com/DavidVega707/mali-panvk/tree/v1.3.0-exp)) — adds Capa 3A Valhall C compiler optimizations and defaults `PANVK_TLS_SPARSE=1` (overridable to `0`).

### Added / Changed
- **Capa 1 — P0 stability fixes (`63d2c07`):** Mesa `26.3.3` backports (`nir_opt_non_uniform_access` for `get_ssbo_size`, `sample_id` clobber affinity for blend shaders in `bi_ra.c`, `DEFERRED_SYNC` / query & dispatch fixes), LOD bias/clamp (`pan_nir_lower_tex.c`), `0086`, and runtime-gated `PANVK_WLS_DRAIN` knob.
- **Capa 2A — CPU/VRAM/CSF optimizations (`fa10e63`):** fast 64-bit `pending_loads` word check (`cs_builder.h`), `0028` (**fixes upstream bug:** enforces 64 KiB slice/array offset alignment for sparse images in `pan_layout.{c,h}` / `panvk_image.c`), `0029`, `0031`, `0047`, and `0082` (**`-150 MB`** BOTW open-world VRAM).
- **Capa 2C — Opt-in `PANVK_TLS_SPARSE` (`3efa8a4`):** backs only physically present cores in device TLS via `KBASE_IOCTL_MEM_ALIAS` with `BASE_MEM_COHERENT_LOCAL`, automatic fallback (`sparse_broken`), and optional `PANVK_TLS_SHRINK_MS` idle shrink timer. Cuts TLS backing on `0x150055` (7 cores / 21 IDs) by **2/3** (**`-112 MiB`** in BOTW, **`-56 MiB`** in Eden; **`-150` to `-262 MiB`** combined real GPU memory savings in BOTW).
- **Capa 3A — Valhall C compiler (`v1.3.0-exp`, `5f94df5`):** `nir_opt_copy_prop` + `nir_opt_constant_folding` after `nir_lower_explicit_io`, paired FAU constant pushing (`va_lower_constants.c`), `0032`/`0041` on `ra_live_slab`, `0033` (**fixes upstream memory leak:** `dag_create(memctx)` instead of `dag_create(ctx)` in `bi_pressure_schedule.c`), `0042`, and `malisx2` `1d3bd66e` (**`-27.8%`** shader compile time).
- **Packaging:** 16 KiB (`0x4000`) ELF `PT_LOAD` alignment on both Adrenotools ZIPs (`minApi: 31`).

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
