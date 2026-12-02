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

---

## 2. Full Disaster Recovery (Rebuild Everything From Zero)

If you ever lose your local environment, you can rebuild the exact driver binaries from this repository alone:

1. **Clone the base `mali_kbase` Mesa port:**
   ```bash
   git clone https://github.com/JimVulkan/mali-panvk.git
   cd mali-panvk
   ```
2. **Apply all 19 VegaVK patches in order:**
   - For **`v1.1.0.1-frontier`** (recommended stable): apply `patches/0001-*.patch` through `patches/0018-*.patch`:
     ```bash
     git am /path/to/VegaVK/patches/000[1-9]-*.patch /path/to/VegaVK/patches/001[0-8]-*.patch
     ```
   - For **`v1.1.0-exp-sparse`** (experimental sparse): apply `0001` through `0019`:
     ```bash
     git am /path/to/VegaVK/patches/*.patch
     ```
3. **Configure & build with Android NDK (r27c, API 31) and Meson/Ninja:**
   See [`PLAN_COMPILACION_PANVK_G720_LINUX.md`](PLAN_COMPILACION_PANVK_G720_LINUX.md) for the exact Meson cross-file and flags, then run:
   ```bash
   ninja -C build-android -j4 src/panfrost/vulkan/libvulkan_panfrost.so
   llvm-strip --strip-unneeded -o libvulkan_panfrost.so build-android/src/panfrost/vulkan/libvulkan_panfrost.so
   ```
4. **Verify on device with the probes in `probes/`:**
   Compile `probes/vk_probe_g720.c` and `probes/vk_probe_g720_v2.c` with `aarch64-linux-android31-clang` and run them over `adb` against `/data/local/tmp/libvulkan_custom.so`.
