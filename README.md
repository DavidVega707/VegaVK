<div align="center">

# VegaVK

**Custom Mesa 27.0-devel PanVK Driver for Arm Mali Valhall / CSF (`v10–v14`)**  
*Verified on POCO X7 Pro · Mali-G720 MC7 · MediaTek MT6899 · Android 17 ARM64 · `mali_kbase` r49*

[![Latest Release](https://img.shields.io/github/v/release/DavidVega707/VegaVK?label=release&color=3B80B7)](https://github.com/DavidVega707/VegaVK/releases/tag/v1.3.0)
[![FauxVkTest](https://img.shields.io/badge/FauxVkTest-116%2F116%20supported%20%7C%200%20fail-2ea44f)](docs/v1.3.0_release_notes.md)
[![Mesa](https://img.shields.io/badge/Mesa-27.0--devel-183760)](https://github.com/DavidVega707/mali-panvk)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

[**Download v1.3.0**](https://github.com/DavidVega707/VegaVK/releases/tag/v1.3.0) ·
[**Release Notes**](docs/v1.3.0_release_notes.md) ·
[**Changelog**](CHANGELOG.md) ·
[**Patch Series**](patches/README.md) ·
[**Source Fork**](https://github.com/DavidVega707/mali-panvk)

</div>

---

## Downloads — `v1.3.0` Universal CSF (`v10–v14`)

| Variant | Description | Package | Branch |
| :--- | :--- | :--- | :--- |
| **`v1.3.0` *(Recommended)*** | Stable stack: Capa 1 + 2A + 2C fixes (`0028` 64 KiB sparse alignment fix, Mesa 26.3.3 fixes) with conservative defaults (`PANVK_TLS_SPARSE=0`, `PANVK_WLS_DRAIN=0`). | [VegaVK-v1.3.0-Universal-CSF.zip](https://github.com/DavidVega707/VegaVK/releases/download/v1.3.0/VegaVK-v1.3.0-Universal-CSF.zip) | [`v1.3.0-stable`](https://github.com/DavidVega707/mali-panvk/tree/v1.3.0-stable) (`3efa8a4`) |
| **`v1.3.0-exp` *(Experimental)*** | Stable + Capa 3A Valhall compiler optimizations (`-27.8%` shader compile time, `0033` `dag_create(memctx)` leak fix, FAU constant pairs) + `PANVK_TLS_SPARSE=1` default (overridable to `0`). | [VegaVK-v1.3.0-exp-Universal-CSF.zip](https://github.com/DavidVega707/VegaVK/releases/download/v1.3.0/VegaVK-v1.3.0-exp-Universal-CSF.zip) | [`v1.3.0-exp`](https://github.com/DavidVega707/mali-panvk/tree/v1.3.0-exp) (`838ba5c`) |

Full notes & env knobs: [`docs/v1.3.0_release_notes.md`](docs/v1.3.0_release_notes.md) · All packages are stripped `ELF64 AArch64` with `PT_LOAD` aligned to **16 KiB** (`0x4000`).

> Previous release: **`v1.2.7`** ([`v1.2.7-rc12`](https://github.com/DavidVega707/mali-panvk/tree/v1.2.7-rc12) / [`v1.2.7-exp-sparse8`](https://github.com/DavidVega707/mali-panvk/tree/v1.2.7-exp-sparse8)) — see [`docs/v1.2.7/RELEASE_NOTES.md`](docs/v1.2.7/RELEASE_NOTES.md) and [`SHA256SUMS.txt`](SHA256SUMS.txt).

## Highlights (`v1.3.0`)

- **Real GPU memory savings (`PANVK_TLS_SPARSE=1` via `MEM_ALIAS` + `BASE_MEM_COHERENT_LOCAL`):**
  - **BOTWRecompAndroid:** `-112 MiB` device TLS (`168 → 56 MiB`); **`-150` to `-262 MiB`** real GPU memory saved in open-world sessions (`1376 MiB` vs `1632 MiB` peak on `left` route).
  - **Eden Emulator:** **`-56 MiB`** exact TLS savings (`84 → 28 MiB`).
- **Compiler wins (`v1.3.0-exp` Capa 3A):** **`-27.8%`** shader compile time, paired FAU constant pushing, `nir_opt_copy_prop` / `nir_opt_constant_folding` before `nir_lower_robust_access`, `ra_live_slab` (`0032`/`0041`), and `dag_create(memctx)` leak fix (`0033`).
- **P0 stability & upstream bug fixes (Capa 1 + 2A):** Mesa `26.3.3` `DEFERRED_SYNC` & `sample_id` blend affinity fixes, `get_ssbo_size` non-uniform access, LOD bias/clamp, `0028` **64 KiB** sparse image slice/array alignment fix, fast 64-bit `pending_loads` word check (`cs_builder.h`), and runtime `PANVK_WLS_DRAIN` / `PANVK_TLS_SHRINK_MS` knobs.
- **Verification (POCO X7 Pro, Mali-G720 MC7, Android 17):**
  - **FauxVkTest:** **`0` failures** on both `v1.3.0` and `v1.3.0-exp` (`116` pass, `1` unsupported `wsi.present_wait`; `valid=True`, UI suite parity with `v1.2.7`).
  - **`MEM_ALIAS` sparse TLS probe:** **`254/254`** checks passing.
  - **Runtime:** `0` `scudo` warnings, `0` `exception 0xc3`, `0` `MESA:E` / `panvk:E` errors in captured BOTW & Eden runs.
  - *Honest note:* Automated `v1.3.0` FauxVkTest benchmark runs flagged several scenes as `unstable` (`gpu_clock_low_scenes: []`); see [`docs/v1.3.0_release_notes.md`](docs/v1.3.0_release_notes.md) for exact medians.

## Installation

1. Download the desired `.zip` from [**Releases → `v1.3.0`**](https://github.com/DavidVega707/VegaVK/releases/tag/v1.3.0).
2. Install it **without extracting** in your app or emulator GPU driver manager.
3. Select the driver and **fully restart the app**.

*Español:* descarga el `.zip` de [`v1.3.0`](https://github.com/DavidVega707/VegaVK/releases/tag/v1.3.0), instálalo sin descomprimir en el gestor de drivers GPU, selecciónalo y reinicia por completo la app.

## Checksums (SHA-256)

| File | ZIP SHA-256 | `libvulkan_panfrost.so` SHA-256 |
| :--- | :--- | :--- |
| `VegaVK-v1.3.0-Universal-CSF.zip` | `aaa05398d0090fad304be7e4248c3ebb2dce07f478df1e959bb9a9b37eb2ce59` | `6b55e63b7c2a7fcc2825a295718bc53880a7ee5bc9558141ece272b16e769ba4` |
| `VegaVK-v1.3.0-exp-Universal-CSF.zip` | `926f756f2cc0e33e13b009d201377e2b9e5ce9a6b5446683e32346b700a714da` | `4a871cc914f314ec6217112a4e54533be947afd7f239bd6861b736ef368c2a02` |

## Repository Structure

```text
VegaVK/
├── README.md                 Overview, downloads and installation
├── CHANGELOG.md              Version history (v1.0.5 – v1.2.7)
├── SHA256SUMS.txt            v1.2.7 release checksums
├── docs/                     Release notes, hardware specs and historical logs
│   ├── v1.3.0_release_notes.md  v1.3.0 Universal CSF (v10–v14) release notes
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
│   ├── v1.2.7/               0001–0008 (rc12) + exp-sparse8/ (0001–0002)
│   └── v1.3.0/               01–04 (Capa 1, 2A, 2C, 3A)
├── probes/                   Standalone Vulkan / kbase hardware probes
│   └── v1.3.0/               TLS sparse/shrink, tiler heap, 0028, Capa 3A inv
└── scripts/                  Packaging and comparison utilities
```

## Known Limitations

- `sparseResidencyAliased`, `shaderResourceResidency`, `residencyNonResidentStrict`, and `VK_EXT_fragment_shader_interlock` (DX12 level `12_0`/`12_1`) are not implemented in PanVK Valhall and are not advertised.
- `wsi.present_wait` is reported as `unsupported` in FauxVkTest on Android `mali_kbase`.
- `PANVK_TLS_SPARSE=1` (default on `v1.3.0-exp`, opt-in on `v1.3.0`) falls back automatically to dense TLS if `MEM_ALIAS` fails; set `PANVK_TLS_SPARSE=0` to force dense mode.

## Credits & License

- **VegaVK:** [DavidVega707](https://github.com/DavidVega707) · Source fork: [DavidVega707/mali-panvk](https://github.com/DavidVega707/mali-panvk)
- **Upstream & Community:** Mesa 3D (PanVK / Panfrost / NIR / `src/poly`), [JimVulkan/mali-panvk](https://github.com/JimVulkan/mali-panvk), [NeeKinG (`pixel-king-group/mali-panvk`)](https://gitlab.com/pixel-king-group/mali-panvk), [bmdhacks/armsx2-turnip](https://github.com/bmdhacks/armsx2-turnip), and [FauxVkTest / FauxVkDB](https://fauxvkdb.canonspike.com)

Licensed under the **MIT License** — see [`LICENSE`](LICENSE) and [`NOTICE.txt`](NOTICE.txt).
