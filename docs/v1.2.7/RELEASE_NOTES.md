# VegaVK `v1.2.7` Release Notes

**Target:** Arm Mali-G720 MC7 (`13b5:c8700010`, Valhall v12) · MediaTek MT6899 (POCO X7 Pro) · Android 17 ARM64 · `mali_kbase` r49 · Mesa 27.0-devel.

## Builds

| Variant | Branch | Commit | ZIP Size | ZIP SHA-256 | `.so` SHA-256 |
| :--- | :--- | :--- | ---: | :--- | :--- |
| **`v1.2.7-rc12`** *(Recommended)* | [`v1.2.7-rc12`](https://github.com/DavidVega707/mali-panvk/tree/v1.2.7-rc12) | `775b625` | `5,641,349` B | `952b98db6fe11d12dbeff38f00e2ab5a84a7bf4d220a88de218717d52525f826` | `1da28541e3a3a80f9a54ef3cfd18b019bc94049a876ad46dc57737541c7a7995` |
| **`v1.2.7-exp-sparse8`** *(Experimental)* | [`v1.2.7-exp-sparse8`](https://github.com/DavidVega707/mali-panvk/tree/v1.2.7-exp-sparse8) | `2d35b79` | `5,648,354` B | `fd75b034ac6261c54379e369948ccb305887548bec49b3759c77e39537f22653` | `584a64a074192c8bc445948deff95fbfb7a9bb5eaa085c90ab63a0b80e7dc43a` |

## Verification

- **POCO X7 Pro (35.7 °C):** `0` compute shader hangs (`panvk_cs_hangs.txt` = 0 bytes), `0` `scudo` warnings, `0` `exception 0xc3` / `group fault`, **FauxVkTest `90/90` & `5/5` steady scenes**.
- **Mali-G1-Ultra (Issue #1):** confirmed `v1.2.6+` eliminated SIGBUS, hangs, and OOM in **Elden Native 0.30**.
- **ELF packaging:** `ELF64 AArch64`, `PT_LOAD` aligned to **16 KiB** (Android 15/16/17).

## Summary of Changes

1. **Compiler (`bifrost_compile.c`, `bi_liveness.c`, `bi_ra.c`, `compiler.h`):** reverse DFS loop finder, hoisted `bi_compute_liveness_ssa()` scratch bitset, exact 64-byte chunked GEN/KILL liveness in `bi_compute_liveness_ra()` (`push_tail`/`pop_tail`/`push_head`), reusable `ra_live_slab`, scratch reuse in `bi_compute_interference()` / `bi_lower_vector()`, and hoisted `bi_writemask` + `uint64_t` zero-skip.
2. **Memory & CSF Safety (`kbase_kmod.{c,h}`, `panvk_mempool.{c,h}`, `csf/panvk_vX_cmd_buffer.c`, `csf/panvk_vX_gpu_queue.c`):** multi-queue `wait_seq` accumulation (`wait_mask` OR, `wait_target` MAX), 4 KiB zeroed guard tails in `cs_pool` and `desc_pool` (flushed once on alloc; partial `[0, transient_offset)` flush in `EndCommandBuffer()`), `info.size == 0` guard in `panvk_pool_alloc_mem()`, and `PANVK_C3_DIAG=1` (default off).
3. **Vertex Bindings (`panvk_cmd_draw.h`, `csf/panvk_cmd_buffer.h`, `panvk_vX_physical_device.c`):** `MAX_VBS = 32` (`maxVertexInputBindings = 32`) on `PAN_ARCH >= 12` (`MAX_VS_ATTRIBS = 16`).
4. **Graphics & Tessellation:** provoking vertex clearing, VS-as-compute workgroup merging disabled for GS/tess emulation, scalarized TCS global stores, GPL isolated FS viewport scissor, `shaderOutputViewportIndex` VS/FS support, `320 MiB` tess heap, dynamic non-GS index cap, and `256`-patch direct chunking.
5. **Experimental (`exp-sparse8` only):** `kbase` sparse buffers / 2D images and `EXT_depth_bias_control.floatRepresentation`.

## Environment Knobs

| Variable | Default | Purpose |
| :--- | :--- | :--- |
| `PANVK_C3_DIAG=1` | `0` (off) | Enables BO live/free ring, `/proc/self/maps`, CSF state dump, and pool labels on queue fault. |
| `PANVK_LAZY_INVAL` | `0` | Optional lazy cache invalidation. |
| `PANVK_BIND_SKIP` | `1` | Skip redundant descriptor/pipeline binds. |
| `KBASE_MEM_GROUP` | `6` | Physical memory group ID (`0`–`15`, falls back to `0` if refused by kernel). |
