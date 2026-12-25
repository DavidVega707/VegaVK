<div align="center">

# VegaVK

**Custom Mesa 27.0-devel PanVK Driver for Arm Mali-G720 MC7**  
*POCO X7 Pro · MediaTek MT6899 · Android 17 ARM64 · `mali_kbase` r49*

[![Latest Release](https://img.shields.io/github/v/release/DavidVega707/VegaVK?label=release&color=3B80B7)](https://github.com/DavidVega707/VegaVK/releases/tag/v1.2.7)
[![FauxVkTest](https://img.shields.io/badge/FauxVkTest-90%2F90%20%7C%205%2F5%20steady-2ea44f)](https://github.com/DavidVega707/VegaVK/releases/tag/v1.2.7)
[![Mesa](https://img.shields.io/badge/Mesa-27.0--devel-183760)](https://github.com/DavidVega707/mali-panvk)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

[**Download v1.2.7**](https://github.com/DavidVega707/VegaVK/releases/tag/v1.2.7) ·
[**Release Notes**](docs/v1.2.7/RELEASE_NOTES.md) ·
[**Changelog**](CHANGELOG.md) ·
[**Patch Series**](patches/README.md) ·
[**Source Fork**](https://github.com/DavidVega707/mali-panvk)

</div>

---

## Downloads — `v1.2.7`

| Variant | Description | Download | Branch |
| :--- | :--- | :--- | :--- |
| **`v1.2.7-rc12`** *(Recommended)* | Standard release. Sparse **off**, `floatRepresentation` **off**. | [VegaVK-G720-mt6899-v1.2.7-rc12.zip](https://github.com/DavidVega707/VegaVK/releases/download/v1.2.7/VegaVK-G720-mt6899-v1.2.7-rc12.zip) | [`v1.2.7-rc12`](https://github.com/DavidVega707/mali-panvk/tree/v1.2.7-rc12) (`775b625`) |
| **`v1.2.7-exp-sparse8`** *(Experimental)* | Full parity with `rc12`, plus `kbase` sparse buffers / 2D images and `EXT_depth_bias_control.floatRepresentation`. | [VegaVK-G720-mt6899-v1.2.7-exp-sparse8.zip](https://github.com/DavidVega707/VegaVK/releases/download/v1.2.7/VegaVK-G720-mt6899-v1.2.7-exp-sparse8.zip) | [`v1.2.7-exp-sparse8`](https://github.com/DavidVega707/mali-panvk/tree/v1.2.7-exp-sparse8) (`2d35b79`) |

Checksums: [`SHA256SUMS.txt`](SHA256SUMS.txt) · All packages are `ELF64 AArch64` with `PT_LOAD` aligned to **16 KiB**.

## Highlights

- **Verified stability (POCO X7 Pro, 35.7 °C):** `0` compute compiler hangs, `0` `scudo` allocator warnings, `0` `exception 0xc3` / `group fault`, **FauxVkTest `90/90` & `5/5` steady scenes**.
- **Mali-G1-Ultra (Issue #1):** confirmed that **`v1.2.6+` eliminated SIGBUS, hangs, and OOM** in **Elden Native 0.30**.
- **Compiler & Runtime Fixes:**
  - `bi_find_loop_blocks()` reverse DFS (fixes $O(V^2)$ hangs in compute shaders).
  - `bi_compute_liveness_ssa()` hoisted scratch bitset (eliminates allocator pressure).
  - `bi_compute_liveness_ra()` exact 64-byte chunked GEN/KILL dirty propagation, reusable `ra_live_slab`, scratch reuse in `bi_compute_interference()` / `bi_lower_vector()`, and `uint64_t` zero-skip interference scanning.
  - Multi-queue `wait_seq` fix (`wait_mask` OR, `wait_target` MAX per queue).
  - 4 KiB zeroed guard tails in `cs_pool` and `desc_pool` (flushed once on alloc; partial `[0, transient_offset)` flush on `EndCommandBuffer()`), plus `info.size == 0` guard in `panvk_pool_alloc_mem()`.
  - `MAX_VBS = 32` (`maxVertexInputBindings = 32`) on `PAN_ARCH >= 12` (`MAX_VS_ATTRIBS = 16`).
  - `PANVK_C3_DIAG=1` diagnostic tracking (off by default).
- **Tessellation & Graphics:** `320 MiB` tess heap, `256`-patch direct chunking, `shaderOutputViewportIndex` VS/FS support, GPL isolated FS viewport scissor, TCS scalarized stores, and provoking vertex fixes.

## Installation

1. Download the desired `.zip` from [**Releases → `v1.2.7`**](https://github.com/DavidVega707/VegaVK/releases/tag/v1.2.7).
2. Install it **without extracting** in your app or emulator GPU driver manager.
3. Select the driver and **fully restart the app**.

*Español:* descarga el `.zip` de [`v1.2.7`](https://github.com/DavidVega707/VegaVK/releases/tag/v1.2.7), instálalo sin descomprimir en el gestor de drivers GPU, selecciónalo y reinicia por completo la app.

## Checksums (SHA-256)

| File | ZIP SHA-256 | `libvulkan_panfrost.so` SHA-256 |
| :--- | :--- | :--- |
| `VegaVK-G720-mt6899-v1.2.7-rc12.zip` | `952b98db6fe11d12dbeff38f00e2ab5a84a7bf4d220a88de218717d52525f826` | `1da28541e3a3a80f9a54ef3cfd18b019bc94049a876ad46dc57737541c7a7995` |
| `VegaVK-G720-mt6899-v1.2.7-exp-sparse8.zip` | `fd75b034ac6261c54379e369948ccb305887548bec49b3759c77e39537f22653` | `584a64a074192c8bc445948deff95fbfb7a9bb5eaa085c90ab63a0b80e7dc43a` |

## Repository Structure

```text
VegaVK/
├── README.md                 Overview, downloads and installation
├── CHANGELOG.md              Version history (v1.0.5 – v1.2.7)
├── SHA256SUMS.txt            Current release checksums
├── docs/                     Release notes, hardware specs and historical logs
│   ├── hardware/             MT6899 / stock Vulkan capability dumps
│   ├── history/              Engineering log and version archive
│   ├── v1.2.4/               v1.2.4 gate report and capabilities
│   ├── v1.2.6/               v1.2.6 release notes and validation logs
│   └── v1.2.7/               v1.2.7 release notes and checksums
├── patches/                  Ordered Mesa patch series grouped by release
│   ├── v1.0.5-v1.0.6/        0001–0006
│   ├── v1.1.0-v1.2.2/        0007–0019
│   ├── v1.2.3-exp/           0020–0024
│   ├── v1.2.4/               01–04
│   ├── v1.2.6/               01–03
│   └── v1.2.7/               0001–0008 (rc12) + exp-sparse8/ (0001–0002)
├── probes/                   Standalone Vulkan / kbase hardware probes
└── scripts/                  Packaging and comparison utilities
```

## Known Limitations

- `sparseResidencyAliased`, `shaderResourceResidency`, `residencyNonResidentStrict`, and `VK_EXT_fragment_shader_interlock` (DX12 level `12_0`/`12_1`) are not implemented in PanVK Valhall and are not advertised.
- Sparse buffer/image support in `v1.2.7-exp-sparse8` remains experimental; use `v1.2.7-rc12` if maximum conservatism is preferred.

## Credits & License

- **VegaVK:** [DavidVega707](https://github.com/DavidVega707) · Source fork: [DavidVega707/mali-panvk](https://github.com/DavidVega707/mali-panvk)
- **Upstream & Community:** Mesa 3D (PanVK / Panfrost / NIR / `src/poly`), [JimVulkan/mali-panvk](https://github.com/JimVulkan/mali-panvk), [NeeKinG (`pixel-king-group/mali-panvk`)](https://gitlab.com/pixel-king-group/mali-panvk), [bmdhacks/armsx2-turnip](https://github.com/bmdhacks/armsx2-turnip), and [FauxVkTest / FauxVkDB](https://fauxvkdb.canonspike.com)

Licensed under the **MIT License** — see [`LICENSE`](LICENSE) and [`NOTICE.txt`](NOTICE.txt).
