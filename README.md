# VegaVK

Custom Mesa PanVK driver for **Mali-G720 MC7** on the POCO X7 Pro (MediaTek MT6899, Android ARM64, Mali kbase r49).

[Download v1.2.6](https://github.com/DavidVega707/VegaVK/releases/tag/v1.2.6) · [Guía en español](docs/v1.2.6/) · [All releases](https://github.com/DavidVega707/VegaVK/releases)

## Choose a driver

**v1.2.6 is a prerelease.** Start with RC1. In Eden, install the ZIP through the GPU driver manager, select it and restart the emulator. Keep your previous driver available for rollback.

| Package | When to use it | Source |
| --- | --- | --- |
| [RC1](https://github.com/DavidVega707/VegaVK/releases/download/v1.2.6/VegaVK-G720-mt6899-v1.2.6-rc1.zip) | General testing with conservative synchronization and sparse memory disabled | [RC1 branch](https://github.com/DavidVega707/mali-panvk/tree/v1.2.6-rc1) |
| [Experimental Sparse](https://github.com/DavidVega707/VegaVK/releases/download/v1.2.6/VegaVK-G720-mt6899-v1.2.6-exp-sparse.zip) | Testing sparse buffers and 2D images. Remapping can stall or cause device loss. | [Sparse branch](https://github.com/DavidVega707/mali-panvk/tree/v1.2.6-exp-sparse) |

Both builds completed 30 rounds of Vulkan probes on Android 17. RC1 passed 360 checks and skipped 60 sparse checks. Experimental Sparse passed 420 checks. See [test logs and checksums](docs/v1.2.6/).

**Eden compatibility report.** A tester reported misaligned shadows and missing clouds. The affected variant and cause remain unconfirmed. The probe suite does not test these scenes.

## Development

- [Documentation and version history](docs/) · [Full source](https://github.com/DavidVega707/mali-panvk)
- [Driver patches](patches/) · [Hardware probes](probes/) · [Packaging and comparison scripts](scripts/)

## Credits & License

- **VegaVK Changes & Builds:** [DavidVega707](https://github.com/DavidVega707)
- **Full Mesa/PanVK Source Fork:** [DavidVega707/mali-panvk](https://github.com/DavidVega707/mali-panvk)
- **Switch / CSF / Valhall Optimizations (`Opt A/B/C`, `fpow`, UBO CSE, `kbase` sync/MRT fixes):** [NeeKinG (`pixel-king-group/mali-panvk`)](https://gitlab.com/pixel-king-group/mali-panvk)
- **Original `mali_kbase` Port:** [JimVulkan/mali-panvk](https://github.com/JimVulkan/mali-panvk)
- **Upstream Driver & Compiler:** Mesa 3D Graphics Library authors (PanVK / Panfrost / NIR)

Additional compiler work from [bmdhacks](https://github.com/bmdhacks/armsx2-turnip).

Licensed under the **MIT License** — see [`LICENSE`](LICENSE) and [`NOTICE.txt`](NOTICE.txt).
