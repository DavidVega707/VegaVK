# R4 Reverse-Engineering Report: `faux_v200.so` vs `faux_rc8_uploaded.so` & `v1.2.3-exp`

**Target Binary:** `faux_v200.so` (`PanVK faux123 universal v2.0.0`, `Mesa 26.3.0-devel (git-30dedff8e1)`, SHA-256 `31fdc15e5a8becd21e813bcd363eec4fcb50efc7f9df957149b696e72a6b15ba`)  
**Comparison Baselines:** `faux_rc8_uploaded.so`, `ab_results.txt`, `ab_probe_results.txt`, and local `v1.2.3-exp` source (`/home/dcortez/panvk_g720_linux/src/mali-panvk`).

---

## 1. `PANVK_LAZY_INVAL` & `PANVK_LAZY_AFTER_MB`

### 1.1 `PANVK_LAZY_INVAL` (Default: `1`) — CSF Cache Invalidation Deferral
- **Env knob & default:** Read in `emit_barrier_csf` (`0xee7760..0xee78b4`) via `getenv("PANVK_LAZY_INVAL")`; default is **`1`** (active whenever unset or `!= "0"`). Counter global at `0x1805528` (`lazy_inval.absorbed`, logged at `0xf9c038`).
- **Mechanism:**
  - When a CSF barrier requests **pure non-L2/LSC invalidation**: `cache_flush.l2 == 0 && cache_flush.lsc == 0 && cache_flush.others == 2 (CS_FLUSH_INVALIDATE)` and the subqueue force-flush bit (`[sp, #0x80]` bit 0) is clear (`0xee7888`):
    - It sets **`subqueue_state->pending_ro_inval = 1`** (`strb w9, [x8, #0xb8]` at `0xee7890`), increments `lazy_inval.absorbed`, and **skips emitting `FLUSH_CACHE2` + `cs_wait_slot(IMM_FLUSH)`**.
  - When a subsequent barrier actually emits a real `FLUSH_CACHE2` (`0xee77d0..0xee77f0`):
    - If `subqueue_state->pending_ro_inval` (`ldrb w9, [x8, #0xb8]` at `0xee77d4`) is set, it clears `[x8, #0xb8]` (`0xee77e8`) and folds `others |= 2 (INVALIDATE)` into the `FLUSH_CACHE2` packet.
- **Note on `0xf06b84`, `0xf27328`, `0xfacac0`:** Separate `+0xb8` byte accesses in `cmd_draw` / framebuffer setup are different struct fields (render-pass subpass attachment array at `+0x458 + 0xb8` and attachment slice `0x58 + 3*0x20`). `pending_ro_inval` deferral lives inside the CSF barrier emitter (`0xee7760..0xee78b4`).

### 1.2 `PANVK_LAZY_AFTER_MB` (Default: `1024` MiB) — Memory Allocation / mmap Deferral (NOT Cache Invalidation)
- **Important clarification:** Despite the similar name, `PANVK_LAZY_AFTER_MB` (`0xdd30cc`) is **unrelated to cache invalidation**.
- **Mechanism:** In `panvk_AllocateMemory` (`panvk_device_memory.c`, `0xdd3080..0xdd3200`), once cumulative allocated device memory exceeds `PANVK_LAZY_AFTER_MB` (default `1024` MiB, overridden unless `PANVK_KBASE_DEVMEM_EAGER` at `0xdd3184` is set), `panvk` defers eager `kbase` devmem/CPU `mmap` until `vkMapMemory` or GPU usage, reducing VA/mmap pressure on high-allocation apps.

---

## 2. `PANVK_BIND_SKIP` & Related Elision / Queue-Submit Knobs

### 2.1 `PANVK_BIND_SKIP` (Default: `1`) — Descriptor Set Bind Elision
- **Callsites:**
  - `v10`/shared `cmd_desc_state_bind_sets` (`0xdedcf4`, called from `0xdedc68`).
  - `v12` `cmd_desc_state_bind_sets` (`0x109e000`, called from `vkCmdBindDescriptorSets2KHR` at `0x109df74` for graphics & compute bind points).
- **Env check:** Checks `PANVK_BIND_SKIP` (`strcmp(getenv("PANVK_BIND_SKIP"), "0") != 0`, cached in `[0x17fb870]`), defaulting to **`1` (enabled)**.
- **Exact Elision Logic:**
  - Iterates `i = 0 .. descriptorSetCount - 1` (`set_idx = firstSet + i`):
    1. Compares bound pointer `state->sets[set_idx] == pDescriptorSets[i]`.
    2. Reads generation stamp `atomic_load(&set + 0x2b4)` and compares against `state->bound_gen[set_idx]` (`[state + 0x330]` / per-set struct stride `0x60`).
    3. Compares all dynamic buffer offsets (`pDynamicOffsets`) against cached dynamic offsets in `state`.
  - If all three match, the set is skipped (`dirty` flag bit stays `0`), avoiding descriptor table rebuilds and push-uniform dirtying.

### 2.2 Vertex Buffer, Pipeline, Shader, and Push-Constant Elision
- **`vkCmdBindVertexBuffers2` (`0x10a1124` on `v12`, `0xe5e78c` on `v10`):**
  - Unconditionally (no env var) compares each incoming `(dev_addr, size)` against cached `[cmdbuf + 0x130d8 + slot * 16]`. Sets `BIT(3)` in `[cmdbuf + 0x13d50]` (`dirty.sysvals` / vertex buffers) **only** if at least one binding changed (`w11 != 0`). `vkCmdBindVertexBuffers` uses Mesa's common `vk_common_CmdBindVertexBuffers` forwarding into `CmdBindVertexBuffers2`.
- **`vkCmdPushConstants2KHR` (`0x10a9964` on `v12`):**
  - Controlled by **`PANVK_PUSH_SKIP`** (`[0x17fb878]`/`[0x17fb87c]`, default **`0`**, `memcmp` at `0x10a99a8` + stat counters at `0x1809d60`).
  - Distinct from **`PANVK_PUSHCONST_CMP`** (`0xeb31ec..0xeb32bc`, default **`0`**), which skips re-uploading identical push-constant ranges during shader/sysval emission.
- **`vkCmdBindPipeline` / `vkCmdBindShadersEXT`:** `vkCmdBindPipeline` (`idx=87`) and `vkCmdBindShadersEXT` (`idx=594`) do not have a `PANVK_BIND_SKIP`-style env knob in `v12_ep` (`0x178c5b8`) or `com_ep` (`0x17840c8`); Mesa common shader/pipeline state handles pipeline/shader objects via `vk_cmd_queue` / `panvk_v12` (`v12_ep` overrides `CmdBindVertexBuffers2`, `CmdBindIndexBuffer2`, `CmdBindDescriptorSets2KHR`, `CmdPushConstants2KHR`, `CmdPipelineBarrier2`, `CmdDraw*`, `CmdDispatch*`).
- **Additional `faux_v200.so` Submit/Barrier Env Knobs (all default `0` unless noted):**
  - `PANVK_SKIP_HEAP_SET` (`0xfa192c`, default `0`): skips redundant `HEAP_SET` CSF commands in `QueueSubmit`.
  - `PANVK_FLUSH_KEEPID` (`0xfa162c`, default `0`) & `PANVK_PREJOB_FLUSH` (`0xfa1f08`, default `0`): CSF pre-job flush tuning in `QueueSubmit` (`0xfa1500..0xfa2100`).
  - `PANVK_SKIP_CMDBUF_CLEAN` (`0xee2efc`, default `0`): skips `kbase` CPU cache clean on cmdbufs.
  - `PANVK_BARRIER_OPT` (default `0`), `PANVK_BARRIER_EPOCH` (default `3`), `PANVK_BARRIER_NOACCESS` (default `0`).

---

## 3. RAM-Scaled GPU Heap (`PANVK_KBASE_HEAP_PERCENT` / `heap_memory_percent`)

- **Function:** `get_device_heaps` (`0xde1f74..0xde203c` in `panvk_physical_device.c`), calling `os_get_total_physical_memory` (`0x144862c`).
- **Total RAM query (`0x144862c`):**
  - Calls `sysconf(98)` (`_SC_PHYS_PAGES`) `* sysconf(39)` (`_SC_PAGESIZE`) — identical in spirit to `os_get_total_physical_memory`, **bypassing** `os_get_gpu_heap_size()`'s hardcoded cap (`src/util/os_misc.h:198`).
- **Scaling logic (`0xde1f8c..0xde203c`):**
  1. Loads `float s8 = instance->drirc.misc.heap_memory_percent` (`ldr s8, [x1, #0x334]`).
  2. If `pan_kmod_dev_is_kbase(dev)` (`ldrb w8, [x0, #0x1630] != 0`) and `s8 == 0.0f`:
     - Queries `os_get_option("PANVK_KBASE_HEAP_PERCENT")` (`0xde1fb0`).
     - Defaults to **`s8 = 1.0f` (`100%` of physical RAM)**!
     - If env string parses to integer `v` with `1 <= v <= 100` (`sub w8, w0, #0x65; cmn w8, #0x64`), sets `s8 = (float)v / 100.0f`.
  3. Non-`kbase` (Panthor DRM) with `s8 == 0.0f` falls back to: `<=1 GiB -> 0.25`, `<=4 GiB -> 0.50`, `>4 GiB -> 0.75`.
  4. Multiplies `total_ram * s8` and aligns down to 1 MiB.
- **Comparison with `v1.2.3-exp`:** `v1.2.3-exp` `panvk_physical_device.c` (`get_device_heaps`) reports `75%` (`~9 GiB` on 12 GiB POCO X7 Pro) or calls `os_get_gpu_heap_size`; `faux_v200.so` defaults `kbase` to **`100%` (~12 GiB)** unless overridden via `PANVK_KBASE_HEAP_PERCENT` or `heap_memory_percent` drirc.

---

## 4. `shaderOutputViewportIndex = 1` on Valhall (`v10` & `v12`) Without Full GS Emulation

- **Feature Advertisement (`panvk_v10_get_physical_device_features` `0xeb8abc`, `panvk_v12_get_physical_device_features` `0x10af234`):**
  - Verified via `vk_physical_device_init` (`0x13c04d8`: `memcpy(pdev + 0x20b, supported_features, 0x22a)`) and `vk_common_GetPhysicalDeviceFeatures2` (`0x13a7924`: reads `[pdev, #0x300]` -> `Vulkan12Features + 0xc0` = `shaderOutputViewportIndex`):
  - `offsetof(struct vk_features, shaderOutputViewportIndex) = 0x300 - 0x20b = 0xf5`.
  - Both `v10` (`0xeb8cb8`) and `v12` (`0x10af42c`) execute `stp x10, x10, [x19, #0xf0]` (`x10 = 0x0101010101010101`), setting **`shaderOutputViewportIndex = true`** (`1`). (Contrast `v1.2.3-exp` `panvk_vX_physical_device.c`, which sets `shaderOutputViewportIndex = false`.)
- **Shader / NIR Rewrite (`0xe75f80..0xe77d00`, `panvk_vX_shader.c`):**
  1. At `0xe761ec..0xe76228`, when compiling pre-rasterization VS (`nir_find_variable_with_location(nir, nir_var_shader_out, 23 /* VARYING_SLOT_VIEWPORT */)` at `0xe761f4`):
     - Rewrites `var->data.location` (`and x8, #~0x3ffffff; orr x8, #0x400000` -> `VARYING_SLOT_VAR0` / general varying slot), re-packs varyings (`0x147f09c`), and clears `BIT(23)` (`~(1<<23)`) in `nir->info.outputs_written` (`[x8, #0x90]`).
  2. At `0xe76234` (`tbnz w8, #0x17`), if the shader wrote `VARYING_SLOT_VIEWPORT`, it creates/compiles the helper NIR compute shader **`"panvk_gpu_prerast_vs_vp_passthrough"`** (`0xe76fb4`, `nir_shader_create` at `0x1476f6c`, `nir_variable_create` at `0x1471e8c`, building SSBO/varying passthrough intrinsics at `0xe77040..0xe77150`) to extract the per-primitive / per-vertex `viewportIndex` out of the relocated varying slot into a GPU run-list buffer without needing full geometry shader emulation.
- **Draw-Time Execution (`vp_run_list` at `0xf4c9fc..0xf4cdf8` in `csf/panvk_vX_cmd_draw.c`):**
  - Called at `0xf2fba4`, `0xf54fc8`, and `0xf5e494` inside `cmd_draw` paths whenever viewport-index passthrough is active (`[x22, #0x432]` / shader flags).
  - Computes draw/index/instance/primitive bounds (`0xf4ca98..0xf4cb4c`), allocates run-list scratch via `0xeb8578`, populates run-list descriptors (`0xf4ccc8..0xf4cd04`), and splits/dispatches draws per viewport index (logging `"panvk: viewport run list does not fit, draw discarded"` at `0x95f23` on overflow).
  - Separate from **`PANVK_V12_VS_SPLIT`** (`0xde6480..0xde6650`), which controls `v12` VS/tiler splitting.

---

## 5. R1/R3 Cross-Check Items

### 5.1 `5551` Alpha-First Formats (`vkGetPhysicalDeviceFormatProperties2` & `pan_format`)
- `vkGetPhysicalDeviceFormatProperties2` (`0xde4690`) calls `vk_format_to_pipe_format` (`0x1715cf4`) and indexes `[pdev + 0x1658]` (`0xcc0200` on `v10`, `0xcc3e00` on `v12`).
- Extracted `panfrost_pipe_format` entries (verified **byte-for-byte identical** in `faux_v200.so` and `faux_rc8_uploaded.so`):
  - `PIPE_FORMAT_A1B5G5R5_UNORM` (`pf = 294`, `0x126`): `0xf8041000` (`MALI_A1_BGR5_UNORM`, `RGBA`, `L`, `VTR_IB`)
  - `PIPE_FORMAT_A1R5G5B5_UNORM` (`pf = 297`, `0x129`, `VkFormat 8`): `0xf8041004` (`MALI_A1_BGR5_UNORM`, `BGRA`, `L`, `VTR_IB`)
  - `PIPE_FORMAT_B5G5R5A1_UNORM` (`pf = 299`, `0x12b`, `VkFormat 7`): `0x10042004` (`MALI_RGB5_A1_UNORM`, `BGRA`, `L`)
  - `PIPE_FORMAT_R5G5B5A1_UNORM` (`pf = 301`, `0x12d`, `VkFormat 6`): `0x10042000` (`MALI_RGB5_A1_UNORM`, `RGBA`, `L`)
- **Comparison with `v1.2.3-exp` (`pan_format.c:337-343`):** `v1.2.3-exp` already defines `A1B5G5R5_UNORM` and `A1R5G5B5_UNORM` with `MALI_A1_BGR5_UNORM` (`_TR___`) and `R5G5B5A1`/`B5G5R5A1` with `MALI_RGB5_A1_UNORM` (`VTR_IB`). Note that `vk_format_to_pipe_format` (`0x1715cf4`) in `faux_v200.so` returns `0` (`PIPE_FORMAT_NONE`) for `VK_FORMAT_A1B5G5R5_UNORM_PACK16` (`1000470000`, `0x3b9febf0`) because Mesa 26.3 maps it only if explicitly wired in `vk_format_to_pipe_format` (whereas `VkFormat 8 = A1R5G5B5_UNORM` maps to `pf=297` and `0x3ba1f5f0` maps to `pf=294`).

### 5.2 `PANVK_CMD_POOL_AUTOTRIM` vs `PANVK_POOL_KEEP_KB`
- **`PANVK_CMD_POOL_AUTOTRIM` is NOT present** in `faux_v200.so`.
- Instead, `faux_v200.so` implements **`PANVK_POOL_KEEP_KB`** (`0xddca00..0xddcf60`):
  - Default mode string `"hw32"` (`0xddce64`), tracking a 32-sample sliding window / high-watermark of command-pool allocation (`0xddccac`) and trimming excess BOs in `panvk_pool_reset` (`0xddca64`).
  - Also includes `PANVK_BO_SLAB` and `PANVK_HEAP_TRIM` (JM).

### 5.3 `bufferDeviceAddressCaptureReplay`
- Verified at `offsetof(struct vk_features, bufferDeviceAddressCaptureReplay) = 0x2d9 - 0x20b = 0xce` (`0x13a78fc`).
- In both `v10` (`0xeb8df4`) and `v12` (`0x10af52c`), `[x19, #0xce]` is set to `w12 = (va_size >= 4 GiB) && !is_kbase` (`[x20, #0x1630] == 0`, checked at `0x10af304..0x10af334`).
- Therefore on Android **`kbase`**, `bufferDeviceAddressCaptureReplay` is **`0` (`false`)**, matching `v1.2.3-exp`.

### 5.4 `atexit` / `u_queue` / `kbase_csf` Teardown
- **`atexit`:** `0` callers in `faux_v200.so`.
- **`__cxa_atexit`:** Only 10 callers (`0xdec228`, `0xfa8c98`, `0x1706c60`, etc. — `.init_array` static singletons using refcounted hash-table helper `0x1451448` / dtor `0x145151c` calling `_mesa_hash_table_destroy` at `0x144ae8c`). No per-device/per-queue `atexit` handlers exist.
- **Threads (`pthread_create` has only 4 sites across the entire `.so`):**
  1. `0x13c147c`: `vk_queue` submit thread — explicitly signaled & joined via `pthread_join` in `vk_queue_finish` (`0x13c1b50..0x13c1c80`, `pthread_join` at `0x13c1b98`).
  2. `0x13fd9bc`: `thrd_create` wrapper (`0x13fd97c`) — joined via `thrd_join` / `pthread_join` (`0x13fbecc`, `0x13fc9c8`, `0x13fc9d4`).
  3. `0x144461c`: `inotify` watcher (`0x14445c0`) — joined at `0x1444928`.
  4. `0x144f958`: `util_queue_create_thread` (`u_queue.c`) — torn down explicitly via `util_queue_finish` (`0x144f8cc`, calling `pthread_join` at `0x144f890`) in `panvk_v12_device_finish` (`0xf9d864`).
- **`kbase_csf` keepalive teardown (`0xfa4f98..0xfa5100`):**
  - `panvk_v12_queue_destroy` (`0xf9fb78`) calls `0xfa4f98` **before** destroying queue BOs (`0x558`, `0x660`).
  - `0xfa4f98` locks `+0x408`, sets stop flag `[x19, #0x464] = 1`, signals cond `+0x430`, unlocks, calls `pthread_join([x19, #0x400])` (`0xfa4fe8`), logs `"kbase: keep-alive stopped after %lu ticks..."` (`0xaeec1`), destroys mutex/cond, unmaps `0x10000` bytes (`munmap` at `0xfa50e8` / kbase unmap), and destroys the keepalive BO (`0x15ed2c0`).

---

## 6. Comparison with `faux_rc8_uploaded.so`, `ab_results.txt`, and `ab_probe_results.txt`

- **`ab_results.txt` / `ab_probe_results.txt`:** Historical A/B vs `faux_rc8_uploaded.so` shows parity on `wls_breakdown` (`v122_exp_o3_opt` GPU `11.95 ms` vs `faux_rc8` `11.99 ms`; total `12.90 ms` vs `12.26 ms`) and slightly higher host/submit overhead on `p4_nbody_probe` (`13.13 ms` vs `12.40 ms`).
- **What `faux_v200.so` adds over `faux_rc8` / `v1.2.3-exp`:**
  1. `PANVK_LAZY_INVAL=1` (`pending_ro_inval` pure-inval `FLUSH_CACHE2` deferral) and `PANVK_BIND_SKIP=1` (desc-set gen+offset elision) + unconditional `CmdBindVertexBuffers2` elision.
  2. `PANVK_KBASE_HEAP_PERCENT` defaulting to `100%` physical RAM (`~12 GiB` vs `75%` / `~9 GiB`).
  3. `shaderOutputViewportIndex=1` via NIR `VARYING_SLOT_VIEWPORT` relocation + `panvk_gpu_prerast_vs_vp_passthrough` compute shader + `vp_run_list` draw splitting.
  4. `PANVK_POOL_KEEP_KB` (`hw32`) replacing `PANVK_CMD_POOL_AUTOTRIM`, plus clean `pthread_join` teardown order on `vk_queue`, `u_queue`, and `kbase_csf` keepalive (`0` `atexit` hazards).
  5. `5551` (`panfrost_pipe_format` entries `294, 297, 299, 301`) and `bufferDeviceAddressCaptureReplay = 0` on `kbase` remain identical to `faux_rc8_uploaded.so` and `v1.2.3-exp`.

---

## 7. Task 2 Verification (`nbody_shared.comp` -> `nbody_shared.spv`)

- Inspected `scratch/wls_breakdown` (`tmp/wls_dump.txt`):
  - Push constants (`16 B` at `.rodata` `0x0910`): `{ dt = 0.01f (0x3c23d70a), N = 4096 (0x1000), eps2 = 0.001f (0x3a83126f), iter = 1 }`.
  - Descriptor set `0`: bindings `0` (`pos_in`) and `1` (`pos_out`), `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER`, `65536 B` each (`4096 * vec4`).
  - Dispatch: `vkCmdDispatch(cmd, 64, 1, 1)`, entry `"main"`, shader path `/data/local/tmp/nbody_shared.spv`.
- Reconstructed `nbody_shared.comp` (`local_size_x = 64`, `shared vec4 tile[64];` = `1024 B` WLS, tiled N-body gravity integration loop over `N` in `64`-body tiles) and compiled with `/usr/sbin/glslangValidator -V --target-env vulkan1.1`.
- Validated with `/usr/sbin/spirv-val --target-env vulkan1.1` (exit `0`) and `/usr/sbin/spirv-dis` (`OpEntryPoint GLCompute %main "main"`, `OpExecutionMode %main LocalSize 64 1 1`, `%tile = OpVariable %_ptr_Workgroup__arr_v4float_uint_64 Workgroup`).