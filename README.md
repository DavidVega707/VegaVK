<div align="center">

# VegaVK

**Mesa 27.0-devel PanVK driver for Arm Mali Valhall / CSF (`v10–v14`)**  
*POCO X7 Pro · Mali-G720 MC7 · MT6899 · Android 17 · `mali_kbase` r49*

[![Latest Release](docs/badges/release-v1.4.5.svg)](https://github.com/DavidVega707/VegaVK/releases/tag/v1.4.5)
[![Vulkan](docs/badges/vulkan-1.4.363.svg)](docs/v1.4.5_release_notes.md)
[![Mesa](docs/badges/mesa-27.0-devel.svg)](https://github.com/DavidVega707/mali-panvk)
[![License: MIT](docs/badges/license-MIT.svg)](LICENSE)

[**Download v1.4.5**](https://github.com/DavidVega707/VegaVK/releases/tag/v1.4.5) ·
[**Release Notes**](docs/v1.4.5_release_notes.md) ·
[**Changelog**](CHANGELOG.md) ·
[**Patches**](patches/README.md) ·
[**Source**](https://github.com/DavidVega707/mali-panvk)

</div>

---

## Download

| File | Vulkan | Page align | Source |
| :--- | :---: | :---: | :--- |
| [`VegaVK-v1.4.5-Universal-CSF.zip`](https://github.com/DavidVega707/VegaVK/releases/download/v1.4.5/VegaVK-v1.4.5-Universal-CSF.zip) | `1.4.363` | `16 KiB` | [`v1.4.5`](https://github.com/DavidVega707/mali-panvk/tree/v1.4.5) |

Older releases: [`v1.4.1`](docs/v1.4.1_release_notes.md), [`v1.4`](docs/v1.4_release_notes.md), [`v1.3.0`](docs/v1.3.0_release_notes.md).

## GPUs

| Arch | GPUs | Status |
| :--- | :--- | :--- |
| `v12` | Mali-G720, Mali-G620 | Tested on Mali-G720 MC7 (`VEGAVK_SPARSE=1`) |
| `v14` | Mali-G1, Mali-G1-Ultra | Works per Issue #1 |
| `v13` | Mali-G625, G725, Immortalis-G925 | Built, not tested on `v1.4` |
| `v11` | Mali-G615, G715 | Built, not tested on `v1.4` |
| `v10` | Mali-G310, G510, G610, G710 | Built, not tested on `v1.4` |

JM GPUs (`v6–v9`: G31, G51, G52, G72, G76, G57, G68, G77, G78) aren't targeted here; use `faux123 v2.0.0` or `malisx2` on those.

## What changed in v1.4.5

- Generalized Mali-G720 optimizations across Universal CSF (`v10–v14`).
- Unlocked untouched MRT store skipping (`0%` -> `86.6%` skipped RTs in Elden Native).
- Accurate Early-Z discard tracking (`discard` `100%` -> `44.2%`, `updateLate` `99.993%` -> `47.4%`).
- Hardware FPK + partial-MRT FPK unlock (`0%` -> `43.0%`, `155,996 / 362,371` DCDs).
- `A2B10G10R10` / `A2R10G10B10` UNORM FP16 color export (`-60%` export `MOV`s).
- `maxVertexInputAttributes = 32` on `v12–v14` (matching `maxVertexInputBindings = 32`, unlocking `DM_VK_INSTANCE=1`).
- Valhall C compiler flow scheduling, `STORE_I128` TLS grouping, and bitwise/UBO overlap passes (`ASTC7` waits `-21.5%`, real Elden shaders `-13.3%` instr / `-48.8%` imm waits).
- Built with C only (no Kraid/Rust).

Full details: [`docs/v1.4.5_release_notes.md`](docs/v1.4.5_release_notes.md).

## Results

POCO X7 Pro, Mali-G720 MC7, Android 17, 120 Hz.

| App | VegaVK | Other drivers |
| :--- | :--- | :--- |
| Elden Native 0.30 (`720p`, `75%`, SGSR 1) | `8.2–8.5 fps` (`106–108 ms`) | `DanishSalute v0.7.0`: `7.0–7.3 fps`, `malisx2 0.8.1`: `5.2–8.7 fps` |
| Valhall Native BOTW (`1x 720p` SGSR) | `23.6–26.6 fps` (`24–27 ms`) | `DanishSalute v0.7.0`: `19.0–22.3 fps` |
| BOTWRecompAndroid | `23.4–24.9 fps` (max `50–60 ms`) | 0 hangs, 0 `0xc3` |
| Elden Native 15-min (`42 °C`) | `6.0–6.5 fps` | 0 errors, 0 faults |
| FauxVkTest | 0 failures | `116/116` on `v1.3.0`, `90/90` UI on `v1.2.7` |

Full details: [`docs/v1.4_release_notes.md`](docs/v1.4_release_notes.md).

## Install

Download `VegaVK-v1.4.1-Universal-CSF.zip` from [Releases](https://github.com/DavidVega707/VegaVK/releases/tag/v1.4.1), import it without unzipping in your emulator's GPU driver settings, select it, and restart the app.

## Checksums

```text
2be3a865872b4d729f2897fb26de6d1504ee3569c9686ee0e96c8e95b08f3201  VegaVK-v1.4.1-Universal-CSF.zip
c97cc82afe0b655acdc98d7c9845e16a6081ec6926e4822f4b02a5ffc87a5d7a  libvulkan_panfrost.so
```

## Repo layout

```text
VegaVK/
├── README.md
├── CHANGELOG.md
├── SHA256SUMS.txt
├── docs/
│   ├── v1.4.1_release_notes.md
│   ├── v1.4_release_notes.md
│   ├── v1.3.0_release_notes.md
│   ├── hardware/
│   ├── history/
│   ├── v1.2.4/
│   ├── v1.2.6/
│   └── v1.2.7/
├── patches/
│   ├── v1.0.5-v1.0.6/
│   ├── v1.1.0-v1.2.2/
│   ├── v1.2.3-exp/
│   ├── v1.2.4/
│   ├── v1.2.6/
│   ├── v1.2.7/
│   ├── v1.3.0/
│   ├── v1.4/
│   └── v1.4.1/
├── probes/
│   └── v1.3.0/
└── scripts/
```

## Limits

- No `VK_EXT_fragment_shader_interlock` (FL `12_1`), `sparseResidencyAliased`, or `sparseResidencyImage3D` on `kbase`.
- `wsi.present_wait` shows as unsupported in FauxVkTest on Android `mali_kbase`.
- `PANVK_TLS_SPARSE=1` falls back to dense TLS if `MEM_ALIAS` fails.

## License

MIT — see [`LICENSE`](LICENSE) and [`NOTICE.txt`](NOTICE.txt). Built on Mesa 3D, [JimVulkan/mali-panvk](https://github.com/JimVulkan/mali-panvk), [NeeKinG](https://gitlab.com/pixel-king-group/mali-panvk), and [bmdhacks/armsx2-turnip](https://github.com/bmdhacks/armsx2-turnip).
