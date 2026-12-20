# R2–R4 Integration, Compatibility, and Smoke Verification Report (`proto/r2-r3-r4`)

**Branch:** `proto/r2-r3-r4` (branched cleanly from `proto/r1-exit-fix` `4596545`; `v1.2.3-exp` `18773b9` and `v1.2.2-stable` `6659751` untouched)  
**Deliverable Binary:** `/home/dcortez/panvk_g720_linux/libvulkan_panfrost_v124_proto.so` (stripped with NDK r27c `llvm-strip --strip-unneeded`, `21,552,232` bytes)  
**Device Target:** Dimensity / Mali-G720 MC7 (`0xc8700010`), `mali_kbase` CSF UAPI v1.30, wireless ADB `192.168.1.24:37471`  
**Commits on `proto/r2-r3-r4`:**
1. `6c1ecb8` — R2 (`r2_jimvulkan_r11.patch`)
2. `1185472` — R3 (`r3_eden_mesa2632.patch`)
3. `eb0b689` — R4 (`r4_perf_heap.patch`)

---

## 1. Commit 1 (R2): `JimVulkan r11` (`8f4647a`) Prototype Port (`6c1ecb8`)

Ported cleanly onto `proto/r1-exit-fix` while preserving `v1.2.3-exp`'s `wake_efd`, `kbase_csf_direct_wait`, `1.5 ms` WFI slice, doorbell fast-path (`0020`–`0024`), and `0006` 2-part `q24` BC2/BC3 encoder:

1. **`VK_EXT_map_memory_placed` via `dma-buf` (`PAN_KMOD_BO_FLAG_KBASE_PLACEABLE`):**
   - `src/panfrost/lib/kmod/kbase_kmod.{h,c}`:
     - Added `PAN_KMOD_BO_FLAG_KBASE_PLACEABLE (1u << 30)` and upfront capability probe (`kbase_dmabuf_available`) trying `/dev/dma_heap/system-uncached` -> `/dev/ion` -> `/dev/dma_heap/system` in `kbase_alloc_dmabuf()`. On this device, `/dev/dma_heap/system` and `/dev/dma_heap/system-uncached` exist while `/dev/ion` is absent.
     - Enforced strict error return in `kbase_kmod_bo_alloc()` when `PAN_KMOD_BO_FLAG_KBASE_PLACEABLE` is requested and dma-buf/ion allocation or `MEM_IMPORT` fails (no silent fallback to `/dev/mali0` `MEM_ALLOC`).
     - Added `anchor_size` tracking for full `munmap` cleanup.
   - `src/panfrost/vulkan/panvk_device_memory.c`: sets `PAN_KMOD_BO_FLAG_KBASE_PLACEABLE` when `enabled_features.memoryMapPlaced && (propertyFlags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT)` or `can_be_exported`.
   - `src/panfrost/vulkan/panvk_vX_physical_device.c`: gates `.EXT_map_memory_placed`, `.memoryMapPlaced`, and `.memoryUnmapReserve` on `!pan_kmod_dev_is_kbase(...) || (supported_bo_flags & PAN_KMOD_BO_FLAG_KBASE_PLACEABLE)`.
2. **`KBASE_IOCTL_MEM_IMPORT_32` & Coherence Candidates (`kbase_kmod.c`):**
   - Added `KBASE_IOCTL_MEM_IMPORT_32` alongside `24B` and `40B`, ordered `csf_cands[]`, `own_cands[]`, `foreign_cands[]`, and `first_cand[3]` atomic fast-path while preserving `v1.2.3-exp` `WB_MMAP` / `GPU_UNCACHED` handling.
3. **Memory, Lifetime, and Queue Fixes:**
   - Unmaps `tracking_page` cleanly on destroy/error, supports state-agnostic `pan_kmod_kbase_sync_detach_group`, marks `kbase_failed` / `VK_ERROR_DEVICE_LOST` on refused JM submits (`csf` already tracks `queue->kbase_lost`).
   - `src/panfrost/vulkan/panvk_mempool.{h,c}`: `PANVK_BO_POOL_MAX_RETAINED (16ull << 20)` and `PANVK_BO_POOL_MAX_BO_SIZE (4ull << 20)` on unshared BO pools, plus `<= 4x` best-fit bound on `big_bo_pool`.
   - `src/panfrost/vulkan/panvk_physical_device.{h,c}`: `PANVK_MAX_ARRAY_LAYERS = 2048` on Android and shared `panvk_heap_budget` per `render_rdev`.
4. **BC7 -> RGBA8 Exact Decoder & BC1/BC2/BC3 Fixes (`panvk_bc_emu.c`, `bc_decoder.glsl`):**
   - Routes `VK_FORMAT_BC7_*` to `R8G8B8A8_UNORM` / `R8G8B8A8_SRGB` (`PANVK_BC7_COMPACT` default `false`; store format maps `R8G8B8A8_SRGB -> R8G8B8A8_UNORM`). Preserved `v1.2.3-exp`'s `BC_OUT_UNORM8` `switch (pc.format)` handling for both BC2/BC3 and BC7.
   - `astc_from_bc1()`: fixed black-texel + darker-endpoint transparent color encoding.
   - `astc_from_bc23()`: uses exact 8-bit endpoint when `amin == amax`, preserving `0006` `q24` for non-uniform alpha.

### R2 Verification Results
- `r2_r3_proto_probe`: `placed_map.normal: PASS` (`unmap=0 reserve=1 munmap=0`), `placed_map.bda: PASS`, `maxArrayLayers=2048`, `bc7_unorm_solid comp=OK [201,101,51,181]`, `bc7_unorm_grad comp=OK [255,129,33,255]`.
- `r2_r3_barrier_micro_probe`: `placed_map: PASS`, `bc[BC1_transp]: PASS`, `bc[BC2_unifA]: PASS`, `bc[BC3_unifA]: PASS`, `bc[BC7_mode6]: PASS` (both `PANVK_BC7_COMPACT=false` and `true`).
- `vk_probe_g720`: `bc1_rgba_decode`, `bc3_decode`, `bc3_decode_gradient`, `bc7_decode` all `PASS`.

---

## 2. Commit 2 (R3): Mesa `26.3.2` Backports & Eden Compatibility Matrix (`1185472`)

### Mesa `26.3.2` Backports
| Upstream Fix | Status on `proto/r2-r3-r4` | Notes |
|---|---|---|
| `panvk/csf`: VRS state copy in `copy_fbd()` + flush + zero `flush_id` | Partial / Backported (`panvk_vX_exception_handler.c`) | Added `cs_flush_stores(&b)` after both `copy_fbd()` calls and `cs_move32_to(&b, flush_id, 0)` before `cs_flush_caches()`. VRS (`VK_KHR_fragment_shading_rate`) is not implemented on this tree (`/* We don't implement VK_KHR_fragment_shading_rate */`), so there is no VRS FBD state to copy. |
| `panvk`: fix consecutive IUB updates | Backported (`panvk_vX_descriptor_set.c`) | Fixed Bifrost `panvk_init_iub()` `cfg.entries = DIV_ROUND_UP(iub_size_dev, 16)` and tightened `write_desc_data()` assert to include `desc_offset`. |
| `panvk`: fix copy descriptors for `CombinedImageSampler` | Backported (`panvk_vX_descriptor_set.c`) | Copies `TEX_SUBDESC(plane)` and (when `!dst_binding_layout->immutable_samplers`) `SAMPLER_SUBDESC(plane)` separately using `MIN2`. Verified `PASS` in `r2_r3_barrier_micro_probe` (`copy_combined_sampler: mut=PASS imm=PASS`). |
| `panvk`: hash immutable sampler descriptor count in layouts | Backported (`panvk_descriptor_set_layout.h`, `panvk_vX_descriptor_set_layout.c`) | Tracks `immutable_sampler_count` and hashes `immutable_sampler_count`, per-binding `has_immutable_samplers`, and `sampler->desc_count` into the BLAKE3 layout key. |

### Eden Compatibility Audit (All 6 Items)
1. **5551 Alpha-First Formats (`R5G5B5A1`, `B5G5R5A1`, `A1R5G5B5`, `A1B5G5R5_KHR`):**
   - **Finding:** Already present in `v1.2.3-exp` (`pan_format.c` & `rt_swizzle_a1_bgr5()` in `pan_desc.c`). Format properties report `opt=0x0001dd81` (`R5G5B5A1`/`B5G5R5A1`) and `0x0001dd83` (`A1R5G5B5`/`A1B5G5R5_KHR`).
   - **Probe Artifact Diagnosis (`r2_r3_proto_probe.c`):** `r2_r3_proto_probe` reports `fails=7` (`bc7_unorm_solid gfx=BAD`, `bc7_unorm_grad gfx=BAD`, `fmt.R5G5B5A1_sample gfx=BAD`, and `fmt.*_rt FAIL` shifted by 1 test) on **all** CSF drivers tested (`r1_fix`, `faux_v200.so`, `r2_proto`, and `v124_proto`) because `r2_r3_proto_probe.c` (lines 945–946 and 1067–1069) calls `vkCmdEndRenderPass` immediately followed by `vkCmdCopyImageToBuffer` with **no** `VkSubpassDependency` and **no** `COLOR_ATTACHMENT_OUTPUT -> TRANSFER` barrier, causing the CSF transfer/compute path to read stale recycled memory.
   - **Verified with Proper Barriers (`r2_r3_barrier_micro_probe`):** All 4 formats **PASS** both render-target CLEAR+STORE and texture sampling:
     - `A1R5G5B5`: `rt=0xfc00 (exp 0xfc00) PASS`, `smp=[255,0,0,255] PASS`
     - `A1B5G5R5`: `rt=0x801f (exp 0x801f) PASS`, `smp=[0,0,255,255] PASS`
     - `R5G5B5A1`: `rt=0xf801 (exp 0xf801) PASS`, `smp=[255,0,0,255] PASS`
     - `B5G5R5A1`: `rt=0x003f (exp 0x003f) PASS`, `smp=[0,0,255,255] PASS`
2. **`shaderFloat64`:** Enabled (`1`) by default; toggleable via `PANVK_SHADER_FLOAT64=0` (`verified float64=0` when set). Tested `PASS` in `vk_probe_g720_v2` (`exp.f64_math`, `exp.f64_torture`).
3. **`VK_EXT_shader_object`:** Enabled (`ext:1 feat.shaderObject:1`) by default; toggleable via `PANVK_SHADER_OBJECT=0` (`verified shaderObj=0` when set). Tested `PASS` in `vk_probe_g720_v2` (`exp.shader_object`).
4. **`bufferDeviceAddressCaptureReplay`:** Correctly `0` on `kbase` (`!kbase` gate in `panvk_vX_physical_device.c:478`).
5. **`VK_EXT_map_memory_placed` (`memoryMapPlaced` / `memoryUnmapReserve`):** Enabled (`1`) and `PASS` via `dma-buf` on `kbase`.
6. **`PANVK_CMD_POOL_AUTOTRIM`:** Already present in `panvk_cmd_pool.c` (default `false`; active on `pan_arch >= 10` for `pool->*_bo_pool`, while CSF `cs`/`desc`/`tls` subqueues use device-level shared pools capped in `panvk_device.c` and unshared pools are capped by R2 `PANVK_BO_POOL_MAX_RETAINED`). `r2_r3_proto_probe` 500-CB loop (`PANVK_CMD_POOL_AUTOTRIM=0` vs `1`): `postReset == post70win = +51652 KiB` (`AUTOTRIM=0`) / `+51676 KiB` (`AUTOTRIM=1`), both `PASS` with zero growth over 70 windows.

---

## 3. Commit 3 (R4): Heap Scaling, `PANVK_LAZY_INVAL`, `PANVK_BIND_SKIP`, and `shaderOutputViewportIndex` (`eb0b689`)

1. **RAM-Scaled GPU Heap (`PANVK_KBASE_HEAP_PERCENT`):**
   - `panvk_physical_device.c` (`get_device_heaps`): when `pan_kmod_dev_is_kbase(device->kmod.dev)` and drirc `heap_memory_percent == OS_GPU_HEAP_SIZE_HEURISTIC`, scales `os_get_total_physical_memory` by `PANVK_KBASE_HEAP_PERCENT` (default `100`, clamped `1..100`).
   - Measured `memoryHeaps[0].size`: `11861491712` bytes (`11312.00 MiB`, matching `faux_v200.so`) at default, and `8484 MiB` with `PANVK_KBASE_HEAP_PERCENT=75`.
2. **`PANVK_LAZY_INVAL` (default `1`):**
   - `csf/panvk_cmd_buffer.h`, `csf/panvk_vX_cmd_{buffer,draw,dispatch,precomp,event}.c`: defers un-waited pure RO L1 invalidations (`l2 == NONE && lsc == NONE && others == INVALIDATE && !(wait_subqueue_mask & BIT(i))`) into `cmdbuf->state.pending_ro_inval_mask`, folding them for free into subsequent `FLUSH_CACHE2` ops, `EndCommandBuffer` `CLEAN` flushes, or flushing before `RUN_IDVS`/`RUN_FRAGMENT`/`RUN_COMPUTE`/events/secondary cmdbufs.
   - Verified functionally in `r2_r3_barrier_micro_probe` (`lazy_inval_semantics: PASS` with both `PANVK_LAZY_INVAL=1` and `0`).
3. **`PANVK_BIND_SKIP` (default `1`):**
   - `panvk_descriptor_set.h`, `panvk_cmd_desc_state.h`, `panvk_vX_descriptor_set.c`, `panvk_vX_cmd_desc_state.c`, `panvk_vX_cmd_draw.c`: adds monotonic `set->gen` (bumped on alloc/write/template/copy/dynbuf update) + `bound_gen[MAX_SETS]` + dynamic offset & `dyn_ssbos` equality check in `cmd_desc_state_bind_sets()` to elide redundant `DESC_STATE` dirtying, and gates `CmdBindVertexBuffers2` elision under the same `panvk_bind_skip_enabled()` helper for clean M4 A/B comparison.
   - Verified functionally in `r2_r3_barrier_micro_probe` (`bind_skip_semantics: set_gen=PASS dyn_off=PASS` with both `PANVK_BIND_SKIP=1` and `0`).
4. **`shaderOutputViewportIndex` Feasibility Assessment (Kept `false` in `v1.2.4`):**
   - Inspected `src/panfrost/compiler/bifrost/valhall/valhall.h` (`va_shader_output_from_loc`, lines 199–211): Valhall hardware `VA_SHADER_OUTPUT_ATTRIB` only supports `VARYING_SLOT_PSIZ`, `VARYING_SLOT_LAYER`, and `VARYING_SLOT_PRIMITIVE_ID` — there is no hardware `VARYING_SLOT_VIEWPORT` attribute output.
   - Existing `v1.2.3-exp` supports multi-viewport for **GS and TES** via `panvk_nir_lower_gs` (compute pre-rasterization writing `PANVK_GS_VIEWPORT_INDEX_SLOT`), `panvk_nir_lower_viewport_scissor_fs`, and `panvk_multi_viewport()` union tiler box.
   - Supporting `shaderOutputViewportIndex = true` for plain **Vertex Shaders** (without GS/TES) requires a `panvk_gpu_prerast_vs_vp_passthrough` compute pass + `vp_run_list` primitive-splitting / multi-draw indirection subsystem (as observed in `faux_v200.so` M2 RE), which touches NIR VS lowering, compute dispatch, and `csf/panvk_vX_cmd_draw.c` draw state. Kept `.shaderOutputViewportIndex = false` for `v1.2.4` stability/non-regression; `stress.vp_index_draw_memory` (GS path) passes (`0 KiB/draw`).

---

## 4. M3 Smoke Verification Summary (`libvulkan_panfrost_v124_proto.so`)

| Check | Result | Notes |
|---|---|---|
| `r2_r3_barrier_micro_probe` (default `LAZY_INVAL=1 BIND_SKIP=1`) | **PASS** (13/13 subtests) | `heap0=11312 MiB`, `placed_map=PASS`, 4x `5551` RT+sample `PASS`, `BC1/2/3/7` `PASS`, `copy_combined_sampler` `PASS`, `bind_skip_semantics` `PASS`, `lazy_inval_semantics` `PASS` |
| `r2_r3_barrier_micro_probe` (`LAZY_INVAL=0 BIND_SKIP=0 HEAP=75 FLOAT64=0 SHADER_OBJ=0`) | **PASS** | `heap0=8484 MiB`, `float64=0`, `shaderObj=0`, all execution subtests `PASS` |
| `r2_r3_barrier_micro_probe` (`PANVK_BC7_COMPACT=true`) | **PASS** | Exact BC7 mode-6 RGBA8 output `[201,101,51,181]` |
| `vk_probe_g720` | **25/25 PASS** | All execution tests including `bc1..bc7`, `stress.many_cbs_one_submit`, `stress.vp_index_draw_memory`, `tess.perf_and_mixed` |
| `vk_probe_g720_v2` | **`fails=0`** | `sparse_buffer_bind` / `sparse_image2d` `SKIP` as expected |
| `r1_dlclose_probe` | **PASS** | `submit=0 wait=0 idle=0 dlclose=0` |
| `kbase_sparse_probe` | **PASS** | CSF v1.30, tracking=OK, MAX nents verified: 16384 |
| `mali_r49_probe` | **PASS** | `0xc8700010` arch 12.0.1, 7 cores, CSF glb_iface OK |
| `wls_breakdown` (`nbody_shared.spv`, wg=4) | **PASS** | `tot=6.84 (min=6.63) sub=0.02 wait=6.82 rec=0.11 gpu=6.33 tsPeriod=76.923` (single smoke run; full cold A/B deferred to M4) |
| `r2_r3_proto_probe` (`AUTOTRIM=0` / `1`) | `placed_map` & `cmd_pool_retention` **PASS** | `fails=7` strictly from missing barriers in `r2_r3_proto_probe.c` (confirmed by `r2_r3_barrier_micro_probe` and comparison against `faux_v200.so` / `r1_fix`) |
| `logcat` (`MESA:E panvk:E DEBUG:F`) & `su -c dmesg` | **CLEAN** | Zero Mesa/panvk/kbase errors or GPU faults |
