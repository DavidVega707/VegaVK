<div align="center">

# VegaVK

**Custom Mesa 27.0-devel PanVK Vulkan drivers for Arm Mali GPUs (`v6–v14`) on Android (`mali_kbase` r49)**  
*Tested on POCO X7 Pro · Mali-G720 MC7 · MT6899 · Android 17 · 16 KiB page aligned*

[![Mesa](docs/badges/mesa-27.0-devel.svg)](https://github.com/DavidVega707/mali-panvk)
[![License: MIT](docs/badges/license-MIT.svg)](LICENSE)

[**Download v1.5-Mesa27**](https://github.com/DavidVega707/VegaVK/releases/tag/v1.5-Mesa27) ·
[**Download v1.4.6**](https://github.com/DavidVega707/VegaVK/releases/tag/v1.4.6) ·
[**Changelog**](CHANGELOG.md) ·
[**Patches**](patches/README.md) ·
[**Source**](https://github.com/DavidVega707/mali-panvk)

</div>

---

## Why Two Bases (and C vs Kraid)?

VegaVK now ships **two active driver bases**, each built in **C** and **Kraid (Rust)** variants from CI (`16 KiB` `PT_LOAD` aligned, `minApi: 31`):

1. **`VegaVK v1.5-Mesa27` — Fastest & Widest Compatibility (`v6–v14`, Vulkan `1.4.370`)**
   - Built on newer Mesa 27.0-devel (`3d8cf514ed` + `zb` + VegaVK Android/kbase fixes).
   - **Widest GPU support:** covers **both JM (`v6–v9`: Mali-G57, G77, G78, etc.) and CSF (`v10–v14`: Mali-G610, G615, G710, G720, G725, G925, G1-Ultra)**.
   - **Full modern feature set:** `197` extensions including `VK_EXT_descriptor_buffer`, `sparseResidencyImage3D`, `sparseResidencyAliased`, and **D3D12 `FL12_0` + `FL12_1` (`46/46 PASS` on C)**.
   - **Fastest throughput:** `8.57–8.97 ms` tessellation (`2.2×` faster than `v1.4.6`, `4.2×` faster than `faux123 v2.0.0`), `545–566 rounds/s` wait latency (`0` stalls ≥20 ms), `10.1–13.3 fps` native (`22.0` presented) in Elden Native with 0 crashes.
   - *Note:* Minor cosmetic 2D loading-screen quirks can still appear on some BC7 UI textures; in-game rendering and stability are clean.

2. **`VegaVK v1.4.6` — Most Conservative / Battle-Tested Stable (`v10–v14`, Vulkan `1.4.363`)**
   - Built on the proven `v1.4.x` Universal CSF base (`v10–v14`) plus `v1.4.6` stability fixes (`any_dest_read` FPK guard, pre-spill liveness, `copy_deref` release fix, `128 KiB` `geom_buf` on `v14`).
   - Best fallback if an app hits any 2D/UI quirk on `v1.5-Mesa27`.

- **`C` variant (Recommended daily driver):** Full compatibility, including `D3D12 FL12_1` ROV interlock (`46/46 PASS` on `v1.5-Mesa27`).
- **`Kraid` variant (Experimental / Fastest shaders):** Uses Mesa's Rust Kraid compiler (`~18–20%` fewer instructions, fastest tessellation and wait latency). ROV interlock (`fl12_1_exec`) is not yet supported in Kraid.

---

## Download

| Release | File | Base / Arch | Vulkan | Compiler |
| :--- | :--- | :--- | :---: | :---: |
| **v1.5-Mesa27** (Recommended) | [`VegaVK-v1.5-Mesa27-C-Universal-CSF.zip`](https://github.com/DavidVega707/VegaVK/releases/download/v1.5-Mesa27/VegaVK-v1.5-Mesa27-C-Universal-CSF.zip) | Mesa 27 (`v6–v14`) | `1.4.370` | C |
| **v1.5-Mesa27** (Experimental) | [`VegaVK-v1.5-Mesa27-Kraid-Universal-CSF.zip`](https://github.com/DavidVega707/VegaVK/releases/download/v1.5-Mesa27/VegaVK-v1.5-Mesa27-Kraid-Universal-CSF.zip) | Mesa 27 (`v6–v14`) | `1.4.370` | Kraid (Rust) |
| **v1.4.6** (Stable Classic) | [`VegaVK-v1.4.6-Universal-CSF.zip`](https://github.com/DavidVega707/VegaVK/releases/download/v1.4.6/VegaVK-v1.4.6-Universal-CSF.zip) | Classic CSF (`v10–v14`) | `1.4.363` | C |
| **v1.4.6** (Experimental) | [`VegaVK-v1.4.6-Kraid-Universal-CSF.zip`](https://github.com/DavidVega707/VegaVK/releases/download/v1.4.6/VegaVK-v1.4.6-Kraid-Universal-CSF.zip) | Classic CSF (`v10–v14`) | `1.4.363` | Kraid (Rust) |

Older releases: [`v1.4.5`](docs/v1.4.5_release_notes.md), [`v1.4.1`](docs/v1.4.1_release_notes.md), [`v1.4`](docs/v1.4_release_notes.md), [`v1.3.0`](docs/v1.3.0_release_notes.md).

---

## Benchmarks & Compatibility (POCO X7 Pro, Mali-G720 MC7, Android 17)

Measured head-to-head on the same device (`31.1–33.5 °C`, crossed 2-round runs on PanProbe CLI + 7 hardware probes):

| Driver | Vulkan / Exts | Hardware Probes | D3D12 `FL12_0` / `FL12_1` | `wait_latency` (rounds/s, p99, stalls ≥20 ms) | `tex_bgra` 1% low | Tessellation (`mixed`) |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| **VegaVK v1.5-Mesa27 (C)** | `1.4.370` / `197` | **7/7 PASS** | **PASS (`46/46`)** | **`545 / 541`** (`2.68–2.88 ms`, **0 stalls**) | **`393.7 / 351.3 fps`** | **`8.97 ms`** |
| **VegaVK v1.5-Mesa27 (Kraid)** | `1.4.370` / `197` | **7/7 PASS** | `FL12_0` PASS *(ROV N/A)* | **`566 / 547`** (`2.66 ms`, **0 stalls**) | `251.4 / 163.6 fps` | **`8.57 ms`** |
| **VegaVK v1.4.6 (C)** | `1.4.363` / `203` | **7/7 PASS** | No `FL12_0/12_1` | — | — | `19.33 ms` |
| **VegaVK v1.4.6 (Kraid)** | `1.4.363` / `203` | **7/7 PASS** | No `FL12_0/12_1` | — | — | `18.5 ms` |
| `faux123 v2.0.0` *(public ref)* | `1.4.363` | — | **FAIL** (`14/60`) | `128` (`22.12 ms`, **76 stalls**) | `245.2 fps` | `36.75 ms` |

### Real-game results (POCO X7 Pro, Mali-G720 MC7, Android 17)

| App | VegaVK | Reference |
| :--- | :--- | :--- |
| Elden Native 0.30 (`720p`, `75%`, SGSR 1) | **`v1.5-Mesa27 (C)`: `10.1–13.3 fps`** (`22.0` presented, 0 crashes) · `v1.4.5`: `8.2–8.5 fps` | `DanishSalute v0.7.0`: `7.0–7.3 fps`, `malisx2 0.8.1`: `5.2–8.7 fps` |
| Valhall Native BOTW (`1x 720p` SGSR) | `23.6–26.6 fps` (`24–27 ms`) | `DanishSalute v0.7.0`: `19.0–22.3 fps` |
| BOTWRecompAndroid | `23.4–24.9 fps` (max `50–60 ms`) | 0 hangs, 0 `0xc3` |
| FauxVkTest | `0` failures (`116/116` on `v1.3.0`) | — |

---

## GPUs

| Arch | GPUs | `v1.5-Mesa27` | `v1.4.6` |
| :--- | :--- | :--- | :--- |
| `v12` | Mali-G720, Mali-G620 | Tested on Mali-G720 MC7 | Tested on Mali-G720 MC7 |
| `v14` | Mali-G1, Mali-G1-Ultra | Supported (`128 KiB` `geom_buf`) | Works per Issue #1 |
| `v13` | Mali-G625, G725, Immortalis-G925 | Built | Built |
| `v11` | Mali-G615, G715 | Built | Built |
| `v10` | Mali-G310, G510, G610, G710 | Built | Built |
| `v6–v9` (JM) | Mali-G57, G68, G77, G78, G52, G76 | **Supported** (untested on device yet) | Not targeted |

---

## Install

Download one of the ZIPs from [Releases](https://github.com/DavidVega707/VegaVK/releases), import it **without unzipping** in your emulator's GPU driver settings (Adrenotools), select it, and restart the app.

## Checksums (SHA-256)

```text
b8f023112aefc0004b552d7ae4f5643dc779970828c8de9b4a33ac3607269e79  VegaVK-v1.5-Mesa27-C-Universal-CSF.zip
f4741e7471ffec9dc2be123abf34d184d95a0771f591e66743f239a86a2c55ad  VegaVK-v1.5-Mesa27-Kraid-Universal-CSF.zip
13b4a11fc2617bff63077c4ce8651349b0e99d482087e5f8ecbcdbb381239677  VegaVK-v1.4.6-Universal-CSF.zip
04be233de21ca9146879b2ab2c57ab9ee6f7893b7642ffbcf81f7eddfe06cea4  VegaVK-v1.4.6-Kraid-Universal-CSF.zip
```

## License

MIT — see [`LICENSE`](LICENSE) and [`NOTICE.txt`](NOTICE.txt). Built on Mesa 3D, [zenithblue-oss/panvk-kbase-android](https://github.com/zenithblue-oss/panvk-kbase-android), [JimVulkan/mali-panvk](https://github.com/JimVulkan/mali-panvk), [DanishSalute](https://github.com/DanishSalute/panvk-danishsalute-g1-ultra), [NeeKinG](https://gitlab.com/pixel-king-group/mali-panvk), and [bmdhacks/armsx2-turnip](https://github.com/bmdhacks/armsx2-turnip).
