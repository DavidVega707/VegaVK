<div align="center">

# VegaVK

**Custom Mesa PanVK Vulkan Driver for Mali-G720 MC7**  
*POCO X7 Pro · MediaTek MT6899 (Dimensity 8400) · Android 17 ARM64 · `mali_kbase` r49*

[![Latest Release](https://img.shields.io/github/v/release/DavidVega707/VegaVK?label=release&color=3B80B7)](https://github.com/DavidVega707/VegaVK/releases/tag/v1.2.7)
[![FauxVkDB Validation](https://img.shields.io/badge/FauxVkDB-91%2F91%20pass-2ea44f)](https://fauxvkdb.canonspike.com/gpu/13b5-c8700010/ae7370381133afba)
[![FauxVkDB Benchmark](https://img.shields.io/badge/Speed%20Score-2324%20(est.)-ED9038)](https://fauxvkdb.canonspike.com/report/6983?src=app)
[![Mesa](https://img.shields.io/badge/Mesa-27.0--devel-183760)](https://github.com/DavidVega707/mali-panvk)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

[**Download v1.2.7**](https://github.com/DavidVega707/VegaVK/releases/tag/v1.2.7) ·
[**FauxVkDB Profile**](https://fauxvkdb.canonspike.com/gpu/13b5-c8700010/ae7370381133afba) ·
[**Benchmark #6983**](https://fauxvkdb.canonspike.com/report/6983?src=app) ·
[**Full Source Fork**](https://github.com/DavidVega707/mali-panvk) ·
[**All Releases**](https://github.com/DavidVega707/VegaVK/releases)

</div>

---

## Overview

**VegaVK** is a custom build of **Mesa 27.0-devel PanVK** targeting **Arm Mali-G720 MC7** (`13b5:c8700010`, Valhall v12) on `mali_kbase` r49 Android devices (tested on POCO X7 Pro, Android 17).  
Packages are built as 16 KiB-aligned `ELF64 AArch64` libraries (`libvulkan_panfrost.so`) ready for GPU driver managers (Eden, Winlator, FauxVkTest, etc.).

## Download & Choose a Variant — `v1.2.7`

| Variant | Highlights | Download | Source Branch |
| :--- | :--- | :--- | :--- |
| **RC5** *(Recommended baseline)* | All v1.2.7 fixes, `320 MiB` tess heap + dynamic index cap + `256`-patch chunking. Sparse **off**, `floatRepresentation` **off**. | [VegaVK-G720-mt6899-v1.2.7-rc5.zip](https://github.com/DavidVega707/VegaVK/releases/download/v1.2.7/VegaVK-G720-mt6899-v1.2.7-rc5.zip) | [`v1.2.7-rc5`](https://github.com/DavidVega707/mali-panvk/tree/v1.2.7-rc5) (`60ef384`) |
| **Experimental Sparse4** | Everything in RC5 + `kbase` sparse buffers / 2D images + `EXT_depth_bias_control.floatRepresentation`. **`91/91 pass` on FauxVkDB**. | [VegaVK-G720-mt6899-v1.2.7-exp-sparse4.zip](https://github.com/DavidVega707/VegaVK/releases/download/v1.2.7/VegaVK-G720-mt6899-v1.2.7-exp-sparse4.zip) | [`v1.2.7-exp-sparse4`](https://github.com/DavidVega707/mali-panvk/tree/v1.2.7-exp-sparse4) (`7ce7559`) |

Checksums are published in [`SHA256SUMS.txt`](https://github.com/DavidVega707/VegaVK/releases/download/v1.2.7/SHA256SUMS.txt).

> **Tip:** Start with **RC5** for the most conservative memory behavior, or **Experimental Sparse4** if you want sparse buffers/2D images and `floatRepresentation` depth bias. Always keep your previous driver handy for rollback.

---

## Verified Results — FauxVkDB (`v1.2.7-exp-sparse4`)

Verified on **POCO X7 Pro** (`MT6899` / `Mali-G720 MC7` / `Android 17` / `11.0 GB RAM`), library SHA-256 `ae7370381133afba…99c56`:

### Feature Validation ([Profile `ae7370381133afba`](https://fauxvkdb.canonspike.com/gpu/13b5-c8700010/ae7370381133afba))

- **`91 / 91` features pass** — **`91 pass` · `0 fail` · `0 crash` · `0 inconclusive`**
- `26 unsupported` · `52 untested` *(neither is a fault)*
- `VkPhysicalDeviceFeatures.tessellationShader`: **`PASS`** (fixed `stage.tess_levels_per_invocation`)
- **Sascha Willems `Terrain tessellation`**: renders full terrain cleanly across all camera angles and zoom levels (no truncation)

### Estimated API / Emulator Compatibility

| Target | Status | Notes |
| :--- | :---: | :--- |
| **DirectX 9 / 10 / 10.1 / 11 / 11.1** (DXVK 1.10.3) | `likely` | All required features and extensions present |
| **DirectX 12 — Level 11_0** (vkd3d-proton) | `likely` | All required features and extensions present |
| **Nintendo Switch** (Fauxium / Eden & forks) | `likely` | All required features and extensions present |
| **DirectX 12 — Level 12_0** | `maybe` | Missing `sparseResidencyAliased`, `shaderResourceResidency`, `residencyNonResidentStrict` |
| **DirectX 12 — Level 12_1** | `no` | Missing `VK_EXT_fragment_shader_interlock` (plus `12_0`) |

### Speed Benchmark ([Report #6983](https://fauxvkdb.canonspike.com/report/6983?src=app))

- **Speed Score:** **`2324`** *(estimate — round 0 DVFS ramp-up triggered variance warning on `oit_linked_lists` and `hdr_2160p`; `0` cooling pauses, `15/15` runs `ok`, `valid: true`)*

| Scene | Median | Average | p95 | Rounds (ms) |
| :--- | ---: | ---: | ---: | :--- |
| `oit_linked_lists` *(1080p)* | **13.86 ms** | 13.99 ms | 14.78 ms | `16.96 → 14.06 → 13.86` |
| `subpasses` *(1080p)* | **8.33 ms** | 8.39 ms | 9.63 ms | `8.91 → 8.33 → 8.33` |
| `compute_nbody` *(1080p)* | **9.49 ms** | 9.90 ms | 13.26 ms | `9.57 → 9.63 → 9.49` |
| `pipeline_barriers` *(1080p)* | **8.28 ms** | 8.32 ms | 9.59 ms | `8.29 → 8.32 → 8.28` |
| `hdr_2160p` *(4K, `R16G16B16A16_SFLOAT`)* | **11.80 ms** | 11.82 ms | 12.77 ms | `16.12 → 11.80 → 11.86` |

<details>
<summary><b>Comparison vs. earlier POCO X7 Pro results on FauxVkDB</b></summary>

| Driver | Speed Score |
| :--- | ---: |
| **`VegaVK-G720-mt6899-v1.2.7-exp-sparse4`** | **`2324`** *(est.)* |
| `VegaVK-G720-mt6899-v1.2.3-exp` | `1788` |
| `EXP_PanVK-faux123-universal-v2.0.0-rc8` | `1770` |
| `VegaVK-G720-mt6899-v1.2.1-exp-sparse` | `1751` |
| `panvk_faux123_v1.1.7` | `1592` |

</details>

---

## What's New in `v1.2.7`

- **Provoking Vertex (`906d34c` / `b795f6d`):** untags `FBD_POINTER` and clears the provoking vertex bit idempotently (`core.provoking_last_three_targets`).
- **GS / Tessellation Instanced (`ccf36c8` / `97d1f65`):** disables workgroup merging for VS-as-compute in GS/tess emulation (`core.gs_instanced_invocations`).
- **TCS Global Output Stores (`78758ca` / `774bbc9`):** scalarizes and aligns TCS global output stores in `poly/nir`.
- **GPL Isolated FS Viewport Scissor (`ddf940c` / `80514d3`):** guards `viewport_rects` load and lowers FS viewport scissor for isolated Graphics Pipeline Libraries (`pipeline_library.fast_link_dynamic_viewport_scissor`).
- **`shaderOutputViewportIndex` (`d9ba7f1` / `9d3a471`):** full VS/FS support with cached viewport table (`core.fs_viewport_index_read`, `core.fs_viewport_index_after_layer`).
- **Large Tessellation Draws (`d3205c6` + `60ef384` / `0623ed7` + `7ce7559`):**
  - Raises `PANVK_TESS_HEAP_SIZE` to **`320 MiB`** (`64 MiB` poly heap + `256 MiB` output arena) and dynamically sizes the non-GS index cap to fit the arena safely (up to `65535 × 64` for `JOB_SIZE_X`). Fixes **Sascha Willems `Terrain tessellation`** truncation.
  - Chunks direct non-GS tessellated draws into **`256`-patch slices** so `panlib_tess_prefix_sum` never overflows and drops patches at high tessellation factors (e.g. `4096` patches @ level `16` = `6.29M` indices). Fixes **`stage.tess_levels_per_invocation`**.
- **Experimental only — `EXT_depth_bias_control.floatRepresentation` (`d9f3d87`):** enabled strictly on `v1.2.7-exp-sparse4` (`depth.bias_float`).
- **Earlier 1.2.4–1.2.6 stack preserved:** R4 RAM-scaled tiler heap, `PANVK_LAZY_INVAL`, `PANVK_BIND_SKIP`, conservative MRT compatibility, CSF state/IDVS improvements, JimVulkan r11 placed map / `MEM_IMPORT_32` / BO pool cap / BC7→RGBA8, and Mesa 26.3.2 backports.

---

## Installation (Guía rápida)

1. Download the desired `.zip` from [**Releases → `v1.2.7`**](https://github.com/DavidVega707/VegaVK/releases/tag/v1.2.7).
2. Open your app/emulator GPU driver manager (e.g. **Eden**, **Winlator**, **FauxVkTest**).
3. Install the `.zip` without extracting it, select the driver, and **fully restart the app** (some apps cache the previously extracted `.so` until restarted).
4. Keep your previous driver installed so you can roll back immediately if needed.

*En español:* descarga el ZIP de [`v1.2.7`](https://github.com/DavidVega707/VegaVK/releases/tag/v1.2.7), instálalo desde el gestor de drivers GPU de tu emulador sin descomprimirlo, selecciónalo y **cierra/reinicia por completo la app**. Empieza por **RC5** si buscas el perfil más conservador, o **Experimental Sparse4** (`91/91 pass`) si necesitas sparse + `floatRepresentation`.

---

## Checksums (SHA-256)

| File | ZIP SHA-256 | `libvulkan_panfrost.so` SHA-256 |
| :--- | :--- | :--- |
| `VegaVK-G720-mt6899-v1.2.7-rc5.zip` | `c444e7a2805911fe649da2b56a395368aec599cd1e398de25bc054a063d023d0` | `6f622c963b8f8c5aa4d1dfe5dcc388b106d04e2bf100621041b3d3d3ecfcda03` |
| `VegaVK-G720-mt6899-v1.2.7-exp-sparse4.zip` | `f1f4046692503f04e7e498a63ddbb47450f910ef8b4187b6c4254dd52f57bee5` | `ae7370381133afba9aeab7c220360e2b56b3c34bcd9b57cdb1297aa5e2a99c56` |

All binaries are verified `ELF64 AArch64` with `PT_LOAD` segments aligned to **16 KiB** (Android 15/16/17 compatible).

---

## Known Limitations

- **DX12 level 12_0 / 12_1:** `sparseResidencyAliased`, `shaderResourceResidency`, `residencyNonResidentStrict`, and `VK_EXT_fragment_shader_interlock` are not implemented in PanVK/Valhall and are intentionally **not** falsely advertised.
- **Experimental Sparse:** remapping sparse buffers/images on `kbase` is still experimental; some workloads may stall or trigger device loss compared to RC5.
- **Benchmark variance warning (Report #6983):** round 0 of `oit_linked_lists` and `hdr_2160p` can run slower during MT6899 DVFS ramp-up before settling in rounds 1–2.
- **Previous releases:** see [`docs/v1.2.6/`](docs/v1.2.6/) and [`v1.2.6` release notes](https://github.com/DavidVega707/VegaVK/releases/tag/v1.2.6) for historical test logs and notes.

---

## Repository Layout

| Path | Description |
| :--- | :--- |
| [`docs/`](docs/) | Documentation, guides (ES/EN), version history and test logs |
| [`patches/`](patches/) | Standalone driver patch series |
| [`probes/`](probes/) | Standalone Vulkan hardware test probes |
| [`scripts/`](scripts/) | Packaging, verification, and comparison scripts |
| [`DavidVega707/mali-panvk`](https://github.com/DavidVega707/mali-panvk) | Full Mesa / PanVK source fork (branches & tags) |

---

## Credits & License

- **VegaVK Changes & Builds:** [DavidVega707](https://github.com/DavidVega707)
- **Full Mesa/PanVK Source Fork:** [DavidVega707/mali-panvk](https://github.com/DavidVega707/mali-panvk)
- **Switch / CSF / Valhall Optimizations (`Opt A/B/C`, `fpow`, UBO CSE, `kbase` sync/MRT fixes):** [NeeKinG (`pixel-king-group/mali-panvk`)](https://gitlab.com/pixel-king-group/mali-panvk)
- **Original `mali_kbase` Port:** [JimVulkan/mali-panvk](https://github.com/JimVulkan/mali-panvk)
- **Additional Compiler Work:** [bmdhacks/armsx2-turnip](https://github.com/bmdhacks/armsx2-turnip)
- **Upstream Driver & Compiler:** Mesa 3D Graphics Library authors (PanVK / Panfrost / NIR / `src/poly`)
- **Testing Platform:** [FauxVkTest / FauxVkDB](https://fauxvkdb.canonspike.com)

Licensed under the **MIT License** — see [`LICENSE`](LICENSE) and [`NOTICE.txt`](NOTICE.txt).
