# VegaVK Engineering Log — Bugs, Kernel Findings & Disaster Recovery

**Author:** [DavidVega707](https://github.com/DavidVega707)  
**Device:** POCO X7 Pro (`2412DPC0AG`, MediaTek Dimensity 8400 / `mt6899`, Mali-G720 MC7, `mali_kbase` r49 CSF 1.0)

This document records the real hardware/kernel issues encountered while building **VegaVK**, how each one was diagnosed on device, and how to rebuild the entire driver from scratch if the local workspace is ever lost.

---

## 1. Problems, Errors & Fixes Discovered

### 1.1 `VK_ERROR_DEVICE_LOST` on 4096 Command Buffers (`utrace` 64 KiB heap)
- **Symptom:** Submitting large batches of command buffers (e.g. 4096 CBs) triggered `VK_ERROR_DEVICE_LOST`.
- **Root Cause:** Allocating a 64 KiB `utrace` heap on `mali_kbase` caused submission/memory pressure failures under high CB counts.
- **Fix (`0006`):** Reverted the 64 KiB `utrace` heap on `kbase`; `stress.many_cbs_one_submit` (2048 non-empty CBs) and `exp.many_cmdbufs_4096` (4096 CBs) pass with `bad=0/4096`.

### 1.2 `>512` CSF Indirect CS Buffers Limit
- **Symptom:** Submissions with more than 512 indirect command stream buffers failed in the `kbase` backend.
- **Fix (`0016`):** Replaced the fixed-size array in `kbase_kmod` with a dynamic submit array supporting arbitrary indirect CS buffer counts.

### 1.3 `BC2` / `BC3` Gradient Corruption & Barrier Overhead
- **Symptom:** Naive 1-partition ASTC 4x4 transcoding produced visible banding on smooth BC2/BC3 alpha and color gradients.
- **Fix (`0008`, `0012`):**
  - Switched BC2/BC3 gradient encoding to **2-partition 4x2/2x4 `q24` ASTC** (`<= 2/255` error).
  - Narrowed the `bc_emu` post-transcode pipeline barrier to `compute -> read` to reduce stall overhead.

### 1.4 Conditional `depthBounds` vs Early-ZS Regression
- **Symptom:** Enabling `depthBounds` unconditionally forced Early-ZS / fragment test regressions on draws that did not use depth bounds.
- **Fix (`0017`):** Implemented conditional `depthBounds` on Valhall (`v9+`) so Early-ZS is only affected when `depthBoundsTestEnable` is active (`exp.depth_bounds: PASS`).

### 1.5 `inheritedQueries` (`occlusion` + `pipelineStatistics`) on Secondary CBs
- **Symptom:** Emulators using secondary command buffers with `VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT` and inherited occlusion/pipeline statistics queries received 0 or failed query results on `mali_kbase` CSF.
- **Fix (`0018`):** Propagated inherited query state through `vkCmdExecuteCommands` in PanVK CSF (`exp.inherited_queries: PASS (samples=4096 prims=1)`).

### 1.6 `sparseBinding` / `sparseResidency` on `mali_kbase` (`mmap failed -12`)
- **Kernel Findings (`kbase_sparse_probe` via `/dev/mali0`):**
  1. `KBASE_IOCTL_MEM_ALIAS` successfully aliases distinct BOs into a single GPU VA (`out_flags=0x480d`).
  2. `handle = 0` holes are **rejected with `ENOMEM`** by `mali_kbase`, so unbound sparse tiles must point to a shared 64 KiB `zero_bo`.
  3. **Bug hit during bring-up:** `vkCreateBuffer` / `vkCreateImage` with `SPARSE_BINDING_BIT` returned `VK_ERROR_OUT_OF_DEVICE_MEMORY` (`-2`). Kernel `dmesg` (`su -c "dmesg | grep -i mali"`) revealed:
     ```
     mali 13000000.mali: mmap failed -12
     ```
     **Why:** `kbase_sparse_rebuild()` passed `stride = res->nr_pages` even when `nents > 1`. `mali_kbase` computes `va_pages = stride * nents`, while `mmap()` requested `res->nr_pages * 4096`, causing `kbase_mmap` to reject the size mismatch with `-ENOMEM` (`-12`).
- **Fix (`0019`):**
  - Pick the largest uniform power-of-two `stride` (`16, 8, 4, 2, 1` pages) where every `stride`-page chunk is contiguous, emit `nents = nr_pages / stride` entries, and `mmap` with `req.out.va_pages * 4096`.
  - Keep retired aliases mapped until resource destruction (`panvk_DestroyBuffer` / `panvk_DestroyImage`) to prevent `GPU_PAGE_FAULT` on in-flight work.
  - Verified on device: `exp.sparse_buffer_bind: PASS` (`align=4096`, `bound=0xcafe1234`) and `exp.sparse_image2d: PASS` (`gran=128x128`, `px0=0xff00ff00`), with zero `dmesg` errors.

### 1.7 `v1.1.0-kraid` vs `v1.1.0-frontier` in Real Games (Mario Kart 8)
- **Test Result:** Real-device ADB testing on `0100152000022000` showed `v1.1.0-frontier` outperformed `v1.1.0-kraid` (the heavy `kraid` compute/experimental paths regressed frame pacing), so **`v1.1.0-frontier`** remains the recommended stable branch.

### 1.8 `v1.2.1-stable`: WLS Reuse, Subqueue `active_mask`, Thread-Gating & Internal Fence Wait (`ks_cond`)
- **Investigation (`wls_breakdown`, `ab_probe`, `p4_nbody_probe` on POCO X7 Pro):**
  1. **Compute `threads_per_core` vs WLS thrashing:** Raising `threads_per_core` helped non-WLS compute (`bench_compute`: `5.23-6.03 ms` -> `4.37-4.88 ms`, `-17%` to `-28%`), while gating `threads_per_core = MIN2(props->max_threads_per_wg, threads_per_core)` when `shader->info.wls_size != 0` prevented WLS occupancy thrashing.
  2. **Barrier-serialized WLS reuse & empty subqueue elimination:** Reusing WLS allocations across barrier-serialized dispatches in `panvk_vX_cmd_dispatch.c` / `emit_barrier_csf`, propagating `contains_timestamp_queries` on `CmdExecuteCommands`, skipping `finish_cs` on empty subqueues, and submitting only `active_mask` in `panvk_queue_submit_kbase` eliminated spurious `VT`/`FRAG` ring kicks and reduced per-submit KCPU sync objects from `3` to `1` (`KBASE_FENCE_DEBUG`).
  3. **Internal CSF wait path (`ks_wait_locked`):** Tracing `ppoll` / `poll` showed `mali_kbase` KCPU `FENCE_SIGNAL` woke `~0.33–1.09 ms` after `kbase_fd` (`kbase_csf_pump` -> `ks_cond`) had already signaled completion. Waiting directly on `ks_cond` (`CLOCK_MONOTONIC`) for internal CSF submissions (retaining lazy `ks_ensure_fd_locked` only for external `sync_file` exports) eliminated 2 `KCPU_QUEUE_ENQUEUE` ioctls per wait and improved `wls_breakdown` `nbody_shared` from `4.72 ms` (`gpu=3.04`) down to `4.18 ms` (`gpu=2.86`).
  4. **MediaTek GED DVFS observation vs `faux_rc8`:** On `nbody_shared` (`1` or `8` dispatches), `faux_rc8` polls `kbase_fd` directly via `ppoll(kbase_fd, 20ms)` (`wait-gpu = 0.08–0.35 ms`), keeping GPU duty cycle >90% so GED ramps clocks faster (`13.04–13.14 ms` vs `14.36–14.81 ms` on `p4_nbody_probe`), whereas `VegaVK v1.2.1-stable` beats `faux_rc8` on `bench_barriers(200x)` (`1.94–3.27 ms`, `min=1.55`) and avoids spec-unsafe shortcuts.
- **Verification on Final Binary (`f485f18`, POCO X7 Pro):**
  - `vk_probe_g720`: **25/25 PASS**
  - `vk_probe_g720_v2`: **12/12 PASS** (`fails=0`, 2 sparse tests `SKIP`)
  - `ab_probe` (3 interleaved rounds): `hdr_2160p_basic black_cells=0/144`, `bench_barriers=1.94/2.88/3.27 ms`, `bench_compute=4.42/4.37/4.88 ms`, `bench_tess_vb=10.19/10.34/9.42 ms`
  - `logcat -s MESA:E panvk:E`: 0 errors.

### 1.9 `v1.2.2-stable` & `v1.2.3-exp`: Doorbell Fast-Path, Zero-Alloc Submit, MT6899 C-States & `-O3`
- **`v1.2.2-stable` (`0019`, `6659751`):**
  - Disabled `VK_EXT_map_memory_placed` (`memoryMapPlaced` / `memoryUnmapReserve`) on `kbase` (`!pan_kmod_dev_is_kbase`).
  - Added `stack_calls[64]` in `panvk_queue_submit_kbase` to avoid heap allocation on typical submits (`<= 20` command buffers).
  - Expanded `~fpow` → `fmul` algebraic chains (`3.0, 4.0, 7.0, 9.0, 10.0, 12.0`) while keeping `max_unroll_iterations = 32`.
  - Added multi-user Android shader cache fallback via `/proc/self/cmdline` (`/data/user/<uid>/<pkg>/cache` → `/data/data/<pkg>/cache` → `/data/local/tmp`).
  - Enabled `VK_EXT_primitives_generated_query` (`PAN_ARCH >= 10`) and raised Valhall Tess/GS limits (`128/128/4096/128/128/64`).
- **`v1.2.3-exp` (`0020`–`0024`, `18773b9`, `-O3` release build):**
  - **Direct wait & `wake_efd` (`0020`–`0023`):** `kbase_csf_direct_begin/wait/end` with `held_dev`, `eventfd` `wake_efd`, `2 ms` `direct_cooldown`, and `c->thread_started = false` before `pthread_join`.
  - **HW doorbell fast-path & zero-alloc submit (`0024`):** Touches `r->io` doorbell directly when `CS_ACTIVE` (skipping `KBASE_IOCTL_CS_QUEUE_KICK`), drops duplicate ring-end `FLUSH_CACHE2`, uses `inline_signals[4]` / stack `signals[8]`, requests high CSF priority (`0` with fallback to `MEDIUM`), and caps `kbase_csf_direct_wait` slices at `1.5 ms` for the first `32 ms` to prevent MT6899 deep C-states (`cpuoff-b`/`clusteroff-b`/`mcusysoff-b`).
  - **Verified vs `faux_rc8` on POCO X7 Pro:** `wls_breakdown` `tot=12.47 ms` (vs `12.53/12.86 ms`), `sub=0.02–0.03 ms` (vs `0.04 ms`), `gpu=12.00 ms` (vs `12.07–12.11 ms`), `bench_barriers=1.58 ms` (1.75x faster), `bench_tess_vb=7.58 ms` (1.39x faster); `vk_probe_g720` `25/25 PASS`, `vk_probe_g720_v2` `12/12 PASS (fails=0)`, `logcat` 0 errors.

---

## 2. Full Disaster Recovery (Rebuild Everything From Zero)

If you ever lose your local environment, you can rebuild the exact driver binaries from this repository alone:

1. **Clone the base `mali_kbase` Mesa port:**
   ```bash
   git clone https://github.com/JimVulkan/mali-panvk.git
   cd mali-panvk
   ```
2. **Apply all 19 VegaVK stable patches in order (`v1.2.2-stable`), plus `patches/exp/*.patch` for `v1.2.3-exp`:**
   ```bash
   git am /path/to/VegaVK/patches/*.patch
   # Optional for v1.2.3-exp:
   git am /path/to/VegaVK/patches/exp/*.patch
   ```
3. **Configure & build with Android NDK (r27c, API 31) and Meson/Ninja (`-Dbuildtype=release` for `-O3`):**
   See [`PLAN_COMPILACION_PANVK_G720_LINUX.md`](PLAN_COMPILACION_PANVK_G720_LINUX.md) for the exact Meson cross-file and flags, then run:
   ```bash
   ninja -C build-android -j4 src/panfrost/vulkan/libvulkan_panfrost.so
   llvm-strip --strip-unneeded -o libvulkan_panfrost.so build-android/src/panfrost/vulkan/libvulkan_panfrost.so
   ```
4. **Verify on device with the probes in `probes/`:**
   Compile `probes/vk_probe_g720.c` and `probes/vk_probe_g720_v2.c` with `aarch64-linux-android31-clang` and run them over `adb` against `/data/local/tmp/libvulkan_custom.so`.
