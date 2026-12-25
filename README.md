<div align="center">

# VegaVK

**Custom Mesa PanVK Vulkan Driver for Mali-G720 MC7**  
*POCO X7 Pro · MediaTek MT6899 (Dimensity 8400) · Android 17 ARM64 · `mali_kbase` r49*

[![Latest Release](https://img.shields.io/github/v/release/DavidVega707/VegaVK?label=release&color=3B80B7)](https://github.com/DavidVega707/VegaVK/releases/tag/v1.2.7)
[![FauxVkTest](https://img.shields.io/badge/FauxVkTest-90%2F90%20%7C%205%2F5%20steady-2ea44f)](https://github.com/DavidVega707/VegaVK/releases/tag/v1.2.7)
[![FauxVkDB Validation](https://img.shields.io/badge/FauxVkDB%20sparse4-91%2F91%20pass-2ea44f)](https://fauxvkdb.canonspike.com/gpu/13b5-c8700010/ae7370381133afba)
[![Mesa](https://img.shields.io/badge/Mesa-27.0--devel-183760)](https://github.com/DavidVega707/mali-panvk)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

[**Download v1.2.7**](https://github.com/DavidVega707/VegaVK/releases/tag/v1.2.7) ·
[**Changelog v1.2.7**](docs/v1.2.7/CHANGELOG_v1.2.7.md) ·
[**v1.2.8 Patch Audit**](docs/v1.2.7/UPSTREAM_PATCH_AUDIT_DIC2026.md) ·
[**Full Source Fork**](https://github.com/DavidVega707/mali-panvk) ·
[**All Releases**](https://github.com/DavidVega707/VegaVK/releases)

</div>

---

## Overview

**VegaVK** is a custom build of **Mesa 27.0-devel PanVK** targeting **Arm Mali-G720 MC7** (`13b5:c8700010`, Valhall v12) on `mali_kbase` r49 Android devices (tested on POCO X7 Pro, Android 17).  
Packages are built as 16 KiB-aligned `ELF64 AArch64` libraries (`libvulkan_panfrost.so`) ready for GPU driver managers (Eden, Winlator, BOTWRecompAndroid, FauxVkTest, etc.).

## Download & Choose a Variant — `v1.2.7`

| Variant | Highlights | Download | Source Branch |
| :--- | :--- | :--- | :--- |
| **`rc12`** *(Recommended)* | Verified clean: **0 hangs · 0 `scudo` · 0 `0xc3`**, FauxVkTest **90/90 & 5/5 steady** (35.7 °C). `MAX_VBS=32` (`v12+`), `chunked-64B` `bi_ra` liveness, 4 KiB guard tails, `PANVK_C3_DIAG=1` (off). Sparse **off**. | [VegaVK-G720-mt6899-v1.2.7-rc12.zip](https://github.com/DavidVega707/VegaVK/releases/download/v1.2.7/VegaVK-G720-mt6899-v1.2.7-rc12.zip) | [`v1.2.7-rc12`](https://github.com/DavidVega707/mali-panvk/tree/v1.2.7-rc12) (`775b625`) |
| **`exp-sparse8`** *(Experimental)* | Full parity with `rc12` + `kbase` sparse buffers / 2D images + `EXT_depth_bias_control.floatRepresentation`. Verified clean: **0 hangs · 0 `scudo` · 0 `0xc3`**, FauxVkTest **90/90 & 5/5 steady** (35.7 °C). | [VegaVK-G720-mt6899-v1.2.7-exp-sparse8.zip](https://github.com/DavidVega707/VegaVK/releases/download/v1.2.7/VegaVK-G720-mt6899-v1.2.7-exp-sparse8.zip) | [`v1.2.7-exp-sparse8`](https://github.com/DavidVega707/mali-panvk/tree/v1.2.7-exp-sparse8) (`2d35b79`) |

Checksums are published in [`SHA256SUMS.txt`](https://github.com/DavidVega707/VegaVK/releases/download/v1.2.7/SHA256SUMS.txt) and [`docs/v1.2.7/SHA256SUMS.txt`](docs/v1.2.7/SHA256SUMS.txt).

> **Tip:** Start with **`v1.2.7-rc12`** for the most conservative memory profile, or **`v1.2.7-exp-sparse8`** if you need sparse buffers/2D images and `floatRepresentation` depth bias. Earlier `rc5` / `exp-sparse4` artifacts remain archived in the release for reference.

---

## Verified Highlights (`v1.2.7-rc12` & `v1.2.7-exp-sparse8`)

- **POCO X7 Pro (Mali-G720 MC7 / MT6899 / Android 17, 35.7 °C):**
  - **0** compute shader compiler hangs (`panvk_cs_hangs.txt` = 0 bytes)
  - **0** `scudo` allocator warnings
  - **0** `exception 0xc3` / `group fault` / `E/MESA` / watchdog stalls
  - **FauxVkTest:** **`90 / 90`**, **5 / 5 steady scenes**
  - **BOTWRecompAndroid:** `24.1–25.3 fps` with `rc9+` (`+4–5 fps` faster than Faux123 `v2.1.0-beta-13` at `20.0–21.1 fps`, `-106 MB` GPU mem, `fbcopy = 0`).
- **Mali-G1-Ultra (Issue #1):** confirmed that **`v1.2.6+` eliminated SIGBUS / hang / OOM** in **Elden Native 0.30**.
- **FauxVkDB (earlier `exp-sparse4` baseline):** [`91/91` features pass](https://fauxvkdb.canonspike.com/gpu/13b5-c8700010/ae7370381133afba) · Speed Score [`2324` (est., Report #6983)](https://fauxvkdb.canonspike.com/report/6983?src=app).

---

## What's New in `v1.2.7-rc12` & `v1.2.7-exp-sparse8`

Full details in [`docs/v1.2.7/CHANGELOG_v1.2.7.md`](docs/v1.2.7/CHANGELOG_v1.2.7.md):

- **Bifrost/Valhall Compiler Hangs Fixed (`bifrost_compile.c`, `bi_liveness.c`, `bi_ra.c`, `compiler.h`):**
  - Reverse DFS worklist in `bi_find_loop_blocks()` (fixes $O(V^2)$ loop hangs).
  - Hoisted scratch bitset in `bi_compute_liveness_ssa()`.
  - Exact **64-byte chunked GEN/KILL dirty propagation** in `bi_compute_liveness_ra()` (`push_tail`/`pop_tail`/`push_head`, `3.8×–3.9×` faster on shader-like CFGs), reusable `ra_live_slab` on `bi_context`, single scratch buffers in `bi_compute_interference()` & `bi_lower_vector()`, and hoisted `bi_writemask` + `uint64_t` zero-skip in interference scans.
- **GPU MMU `exception 0xc3` & Multi-Queue Sync Fixed (`kbase_kmod.{c,h}`, `panvk_mempool.{c,h}`, `csf/panvk_vX_cmd_buffer.c`, `csf/panvk_vX_gpu_queue.c`):**
  - Multi-queue `wait_seq` accumulates `wait_mask` (OR) and `wait_target[q]` (MAX per queue).
  - **4 KiB zeroed guard tails** in `cs_pool` and `desc_pool` (flushed once on alloc; `EndCommandBuffer()` flushes only `[0, transient_offset)` on active slab) + `info.size == 0` guard in `panvk_pool_alloc_mem()`.
  - Diagnostic `c3diag` (`bo_live_list`, 8192-entry `bo_free` ring, `/proc/self/maps`, CSF state dump, pool tags) gated behind **`PANVK_C3_DIAG=1`** (default **off**).
- **`MAX_VBS = 32` on `PAN_ARCH >= 12`** (`panvk_cmd_draw.h`, `csf/panvk_cmd_buffer.h`, `panvk_vX_physical_device.c`), keeping `MAX_VS_ATTRIBS = 16`.
- **Previous `v1.2.7` fixes included:** provoking vertex (`906d34c`), GS/tess VS-as-compute workgroup merging (`ccf36c8`), TCS global stores (`78758ca`), GPL FS viewport scissor (`ddf940c`), `shaderOutputViewportIndex` (`d9ba7f1`), `320 MiB` tess heap + dynamic index cap (`d3205c6`), `256`-patch chunking (`60ef384`).
- **Experimental (`exp-sparse8` only):** `EXT_depth_bias_control.floatRepresentation` (`d9f3d87`) and `kbase` sparse buffers / 2D images.

---

## Checksums (SHA-256)

| File | ZIP SHA-256 | `libvulkan_panfrost.so` SHA-256 |
| :--- | :--- | :--- |
| **`VegaVK-G720-mt6899-v1.2.7-rc12.zip`** | `952b98db6fe11d12dbeff38f00e2ab5a84a7bf4d220a88de218717d52525f826` | `1da28541e3a3a80f9a54ef3cfd18b019bc94049a876ad46dc57737541c7a7995` |
| **`VegaVK-G720-mt6899-v1.2.7-exp-sparse8.zip`** | `fd75b034ac6261c54379e369948ccb305887548bec49b3759c77e39537f22653` | `584a64a074192c8bc445948deff95fbfb7a9bb5eaa085c90ab63a0b80e7dc43a` |

All binaries are verified `ELF64 AArch64` with `PT_LOAD` segments aligned to **16 KiB** (Android 15/16/17 compatible).

---

## Next Up — `v1.2.8`

See the verified upstream audit table in [`docs/v1.2.7/UPSTREAM_PATCH_AUDIT_DIC2026.md`](docs/v1.2.7/UPSTREAM_PATCH_AUDIT_DIC2026.md) covering `DanishSalute/panvk-danishsalute-g1-ultra`, `freefrank/mali-g2-panvk`, and `zenithblue-oss/panvk-kbase-android` against `Mali-G720 / v12 / MT6899`.

## Repository Layout

| Path | Description |
| :--- | :--- |
| [`docs/v1.2.7/`](docs/v1.2.7/) | `v1.2.7` changelog, checksums, and December 2026 upstream patch audit |
| [`patches/v1.2.7/`](patches/v1.2.7/) | Standalone `v1.2.7-rc12` patch series (`0001`–`0008`) |
| [`patches/exp/v1.2.7-exp-sparse8/`](patches/exp/v1.2.7-exp-sparse8/) | `v1.2.7-exp-sparse8` delta patches |
| [`probes/`](probes/) | Standalone Vulkan hardware test probes |
| [`scripts/`](scripts/) | Packaging, verification, and comparison scripts |
| [`DavidVega707/mali-panvk`](https://github.com/DavidVega707/mali-panvk) | Full Mesa / PanVK source fork (branches & tags) |

## Installation

1. Download the desired `.zip` from [**Releases → `v1.2.7`**](https://github.com/DavidVega707/VegaVK/releases/tag/v1.2.7).
2. Install the `.zip` without extracting it in your GPU driver manager (Eden, Winlator, BOTWRecompAndroid, FauxVkTest, etc.).
3. Select the driver and **fully restart the app**.

## Credits & License

- **VegaVK Changes & Builds:** [DavidVega707](https://github.com/DavidVega707)
- **Full Mesa/PanVK Source Fork:** [DavidVega707/mali-panvk](https://github.com/DavidVega707/mali-panvk)
- **Upstream & Community References:** [NeeKinG (`pixel-king-group/mali-panvk`)](https://gitlab.com/pixel-king-group/mali-panvk) · [JimVulkan/mali-panvk](https://github.com/JimVulkan/mali-panvk) · [DanishSalute/panvk-danishsalute-g1-ultra](https://github.com/DanishSalute/panvk-danishsalute-g1-ultra) · [freefrank/mali-g2-panvk](https://github.com/freefrank/mali-g2-panvk) · [zenithblue-oss/panvk-kbase-android](https://github.com/zenithblue-oss/panvk-kbase-android)
- **Upstream Driver & Compiler:** Mesa 3D Graphics Library authors (PanVK / Panfrost / NIR / `src/poly`)
- **Testing Platform:** [FauxVkTest / FauxVkDB](https://fauxvkdb.canonspike.com)

Licensed under the **MIT License** — see [`LICENSE`](LICENSE) and [`NOTICE.txt`](NOTICE.txt).
