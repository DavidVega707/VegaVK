# VegaVK — Custom PanVK Driver for Mali-G720 (MediaTek `mt6899` / `mali_kbase` r49)

**Author:** [DavidVega707](https://github.com/DavidVega707)  
**Target GPU:** ARM Mali-G720 MC7 (Valhall v12 / `PAN_ARCH 12`, Dimensity 8400 / `mt6899`, POCO X7 Pro)  
**Kernel Backend:** Proprietary `mali_kbase` CSF (`r49`, `/dev/mali0`)  
**Vulkan API:** Vulkan 1.4.363 (based on Mesa 27.0-devel PanVK + `JimVulkan/mali-panvk`)

---

## Releases & Driver Variants

Download the ready-to-use driver ZIPs from the **[Releases](../../releases)** page:

| Package | Branch / Tag | Status | Highlights |
| :--- | :--- | :--- | :--- |
| [VegaVK-G720-mt6899-v1.2.6-rc1.zip](../../releases/tag/v1.2.6) | [v1.2.6-rc1](https://github.com/DavidVega707/mali-panvk/tree/v1.2.6-rc1) | Release candidate | CSF fixes, IDVS specialization and guarded color writeback. [30 probe runs](docs/v1.2.6/) |
| [VegaVK-G720-mt6899-v1.2.6-exp-sparse.zip](../../releases/tag/v1.2.6) | [v1.2.6-exp-sparse](https://github.com/DavidVega707/mali-panvk/tree/v1.2.6-exp-sparse) | Experimental | Sparse buffers and 2D images on supported kbase devices. [Limits and test results](docs/v1.2.6/) |
| **`VegaVK-G720-mt6899-v1.2.3-exp.zip`** | `v1.2.3-exp` | Experimental (`-O3`) | `v1.2.2` + `direct_begin/wait/end` + `wake_efd`, HW doorbell fast-path (`CS_ACTIVE`), zero-alloc submit (`inline_signals`), 1.5 ms WFI C-state slice, high CSF priority (`0`), beats `faux_rc8` on `wls_breakdown` (`12.47 ms`), `bench_barriers` (`1.58 ms`), and `bench_tess_vb` (`7.58 ms`) |
| **`VegaVK-G720-mt6899-v1.2.2-stable.zip`** | `v1.2.2-stable` | **Latest Stable** | `v1.2.1-stable` + `stack_calls[64]`, extra `~fpow→fmul` chains, honest `VK_EXT_map_memory_placed` off on `kbase`, multi-user Android shader cache fallback (`/proc/self/cmdline`), `VK_EXT_primitives_generated_query`, Valhall Tess/GS limits (`128/4096/64`) |
| **`VegaVK-G720-mt6899-v1.2.1-stable.zip`** | `v1.2.1-stable` | **Stable** | `v1.2.0-frontier` + `threads_per_core` WLS gating, barrier-serialized WLS reuse, subqueue `active_mask`, `contains_timestamp_queries` skip, `ks_cond` internal CSF wait (`-17%` to `-28%` compute vs `v1.2.0`), zero `MESA:E` errors |
| **`VegaVK-G720-mt6899-v1.2.0-frontier.zip`** | `v1.2.0-frontier` | **Frontier** | `v1.1.1-frontier` + NeeKinG CSF RO-L1 barrier elision (`Opt A/C`), per-RT FP16 color export (`Opt B`), `fpow→fmul`, UBO `CSE` vectorization, `QueueSignalReleaseImageANDROID` & MRT `BLEND` RA fixes |
| **`VegaVK-G720-mt6899-v1.1.1-frontier.zip`** | `v1.1.1-frontier` | **Fast Frontier** | `v1.0.6.5` fast register-allocation baseline + `inheritedQueries`, `depthBounds`, `>512` CS buffers, `shaderFloat64`, `VK_EXT_shader_object`, `f32` atomics, `minLod`, 2-part BC2/BC3 ASTC |
| **`VegaVK-G720-mt6899-v1.1.0.1-frontier.zip`** | `v1.1.0-frontier` | **Stable** | Full frontier feature set + `inheritedQueries` (`occlusion` + `pipelineStatistics`) + `depthBounds` + `>512` CSF indirect CS buffers |
| **`VegaVK-G720-mt6899-v1.1.0-exp-sparse.zip`** | `v1.1.0-exp-sparse` | **Experimental** | Everything in `v1.1.0.1-frontier` + `sparseBinding`, `sparseResidencyBuffer`, `sparseResidencyImage2D` via `KBASE_IOCTL_MEM_ALIAS` |
| **`VegaVK-G720-mt6899-v1.0.6.5.zip`** | `v1.0.6.5` | **High-Score / Record** | Benchmark-tuned `v1.0.6` build (highest web/FauxVkDB score among the `v1.0.x` series) |
| **`VegaVK-G720-mt6899-v1.0.6.zip`** | `v1.0.6` | **Rock-Solid Stable** | Most stable daily-driver release for general emulation |
| **`VegaVK-G720-mt6899-v1.0.5.zip`** | `v1.0.5` | **Legacy Baseline** | Initial `mt6899` baseline release |

> **Compatibility note:** Both ZIPs package `libvulkan_panfrost.so` with Adrenotools-compatible `meta.json` (`minApi: 31`) for Android emulators/loaders (GameHub, Winlator, Eden/Sudachi, etc.).

---

## Key Features Implemented

### Core & Compatibility (`v1.0.5` → `v1.1.0.1-frontier`)
- **`inheritedQueries`** (`occlusion` + `pipelineStatistics` on secondary command buffers): Emulated on `mali_kbase` CSF via `vkCmdExecuteCommands` query state propagation.
- **Conditional `depthBounds` (`v9+`):** Implemented without forcing Early-ZS regression on unrelated draws.
- **`>512` CSF Indirect CS Buffers:** Dynamic submit array in `kbase_kmod` to handle workloads submitting >512 command buffers in a single `vkQueueSubmit` (fixes 4096-CB `DEVICE_LOST`).
- **`VK_EXT_shader_object`:** Enabled on Valhall (`PAN_ARCH >= 9`).
- **`shaderFloat64`:** Enabled on Valhall via SPIR-V `softfp64` lowering library.
- **`VK_EXT_shader_atomic_float` (`f32` add/min/max):** Emulated on Valhall via `nir_lower_atomics`.
- **`shaderResourceMinLod`:** Enabled with `lower_txd_clamp`.
- **`VK_EXT_extended_dynamic_state2` / `3`:** `patchControlPoints`, `depthClipNegativeOneToOne`, `polygonMode`.
- **BC2/BC3 → 2-partition ASTC (4x2/2x4 q24):** Improved gradient accuracy (`<= 2/255` error) with narrowed `bc_emu` compute→read barrier.

### Experimental Sparse Memory (`v1.1.0-exp-sparse`)
- **`sparseBinding`**, **`sparseResidencyBuffer`**, **`sparseResidencyImage2D`** on `mali_kbase`:
  - Uses `KBASE_IOCTL_MEM_ALIAS` to compose sparse virtual regions from bound `VkDeviceMemory` BOs and a shared 64 KiB `zero_bo` for unbound tiles.
  - Supports multi-stride (`16, 8, 4, 2, 1` pages) aliasing and retires previous aliases safely until resource destruction to avoid `GPU_PAGE_FAULT`.

---

## Hardware Verification (POCO X7 Pro — Mali-G720 MC7)

Verified directly on `/dev/mali0` (`mali_kbase` CSF 1.0):

- **`vk_probe_g720`:** **25/25 PASS** (BC1–BC7 decode, `nullDescriptor`, nested maps, texel buffer punning, 2048 CBs/submit, 32 samplers, tessellation, geometry shaders, MRT partial kill, `vertexPipelineStoresAndAtomics`, `variableMultisampleRate`, `dualSrcBlend`, `fragmentStoresAndAtomics`, `shaderInt16`, `int64` shared atomics)
- **`vk_probe_g720_v2`:** **14/14 PASS (`SUMMARY: fails=0`)**:
  - `feat.shaderResourceMinLod_grad`: PASS
  - `feat.eds3_DepthClipNeg1To1`: PASS
  - `feat.eds2_PatchControlPoints`: PASS
  - `exp.f32_atomic_add`: PASS (`global=256.00`, `shared=16.00`)
  - `exp.f64_math` & `exp.f64_torture`: PASS
  - `exp.shader_object`: PASS
  - `exp.many_cmdbufs_4096`: PASS (`bad=0/4096`)
  - `exp.trig_sincos`: PASS (`max_err=2.53518e-05`)
  - `exp.fb_local_barrier_overdraw`: PASS
  - `exp.depth_bounds`: PASS
  - `exp.inherited_queries`: PASS (`samples=4096 prims=1`)
  - `exp.sparse_buffer_bind`: PASS (`bind=0 align=4096 bound=0xcafe1234`)
  - `exp.sparse_image2d`: PASS (`bind=0 sreq=1 gran=128x128 px0=0xff00ff00`)

---

## Repository Contents

- [`probes/`](probes/) — On-device Vulkan & `mali_kbase` test probes (`vk_probe_g720.c`, `vk_probe_g720_v2.c`, `kbase_sparse_probe.c`).
- [`patches/`](patches/) — Full clean patch series (`0001`–`0019` for `v1.2.2-stable`, plus `patches/exp/0020`–`0024` for `v1.2.3-exp`) against `JimVulkan/mali-panvk`.
- [`scripts/`](scripts/) — Packaging and report comparison scripts (`package_dual.py`, `compare_reports.py`).
- [`docs/`](docs/) — Hardware profile (`hardware_mt6899_r49.json`), build guide, and [`ENGINEERING_LOG.md`](docs/ENGINEERING_LOG.md) (all bugs, `dmesg` findings, and full rebuild-from-zero instructions).
- [`NOTICE.txt`](NOTICE.txt) & [`LICENSE`](LICENSE) — MIT license and third-party notices.

---

## Credits & License

- **VegaVK Changes & Builds:** [DavidVega707](https://github.com/DavidVega707)
- **Full Mesa/PanVK Source Fork:** [DavidVega707/mali-panvk](https://github.com/DavidVega707/mali-panvk)
- **Switch / CSF / Valhall Optimizations (`Opt A/B/C`, `fpow`, UBO CSE, `kbase` sync/MRT fixes):** [NeeKinG (`pixel-king-group/mali-panvk`)](https://gitlab.com/pixel-king-group/mali-panvk)
- **Original `mali_kbase` Port:** [JimVulkan/mali-panvk](https://github.com/JimVulkan/mali-panvk)
- **Upstream Driver & Compiler:** Mesa 3D Graphics Library authors (PanVK / Panfrost / NIR)

Licensed under the **MIT License** — see [`LICENSE`](LICENSE) and [`NOTICE.txt`](NOTICE.txt).
