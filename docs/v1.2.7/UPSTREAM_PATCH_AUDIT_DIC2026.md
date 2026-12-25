# Upstream Patch Audit — December 24, 2026 (`Mali-G720 / v12 / MT6899`)

Read-only audit of active upstream repositories against VegaVK **`v1.2.7-rc12`** (`wt-rc2`) to plan **`v1.2.8`** (without Kraid).

## 1. [`DanishSalute/panvk-danishsalute-g1-ultra`](https://github.com/DanishSalute/panvk-danishsalute-g1-ultra/tree/main/driver/patches)

| Patch | Already in `v1.2.7-rc12`? | Applies to `v12`? | Risk / coherency | Expected impact |
| :--- | :--- | :--- | :--- | :--- |
| `0002` (DRM syncobj) | **Yes** (`panvk_vX_device.c:671`) | Yes | — | Included |
| `0015` / `0016` (`bi_helper_invocations`) | **Yes** (`4596545`) | Yes | — | Included |
| `0028` (`interleaved_64k` small mips) | **No** | Yes (if 64k mod used) | Low | High VRAM (~500 KiB/mipmapped tex) |
| `0029` (avoid tiled AFBC if >10% waste) | **No** | Yes | Low | High VRAM (256² RGBA8 mip: `804 → 354 KiB`) |
| `0048` (`MEM_RELEASE_UNMAPPED` ioctl 81) | **No** | Check kernel r49 MT6899 | Medium (fallback on `ENOTTY`/`EINVAL`) | Very high RAM/VRAM if uAPI 1.38 retains unmapped pages |
| `0034` (SLC `group 6`) | **Yes** (`kbase_kmod.c:211,1054,3805`) | Yes (fallback to 0) | — | Included (`KBASE_MEM_GROUP`) |
| `0088` (coherent pools default ON) | **No** | **Careful**: `is_io_coherent = false` | **High** if no ACE-Lite/ACE | Only after real HW coherency probe |
| `0089` (`kbase_probe_cached_coherent` + cached+coherent type) | **No** | Only if probe confirms ACE-Lite/ACE | Low (auto-disabled if incoherent) | High for CPU reads of mapped memory |
| `0031` (keep VS driver set when only desc sets change) | **No** | Yes | Low | Medium-high CPU (skips >600 B/draw) |
| `0047` (`cs_flush_load_to` without loop) | **No** | Yes | Very low | Medium CPU (~`-8%` draw recording) |
| `0032` (retry 32-reg RA with alternative orders) | **No** | Yes | Low (+cold compile ms) | **Very high GPU** (~20% PS fit in 32 regs = 2× occupancy) |
| `0033` (try alternative schedules when >32 regs) | **No** | Yes | Low (+cold compile ms) | **High GPU** (complements `0032`) |
| `0041` (register preference hints to avoid copies) | **No** | Yes | Low | Medium GPU (`-5.5k` instrs across 1,104 PS) |
| `0042` (pair co-used constants in one 64-bit FAU slot) | **No** | Yes | Low | Medium-high GPU (`-3.9k` instrs, `-21` PS >32 regs, ~`-4%` VS cycles) |
| `0043` (`mediump_16bit_alu`) | **Yes** (`panvk_vX_shader.c:464-475`) | Yes (ON by default) | — | Included |
| `0044` (link/prune varyings VS→FS) | **No** | Guard `#if PAN_ARCH >= 14`, generic NIR | Medium (test on `v12`) | **High GPU** (less VS→FS traffic & interpolation) |
| `0045` (`compare_u32` FAU descending) | **Yes** (`bifrost_compile.c:4267-4274`) | Yes | — | Included |
| `0072` (split VS with control flow) | **No** | Yes | Low | Medium GPU (VS with loops/branches) |
| `0049` / `0050` / `0051` / `0071` (HSR prepass / early ATEST) | **No** | **No** (`PAN_ARCH >= 13`; G720 is `v12`) | — | Not applicable to `v12` |
| `0035` / `0036` (group-scope sync / no drain) | **No** | **No without `0006`** (1 queue group) | High on current `v12` | Requires `0006` |
| `0037` (skip timestamp lists when no TS) | **Partial** (`EndCommandBuffer` filters; check `cmd_draw.c`) | Yes | Low | Low-medium GPU/CSF |
| `0038` (`PANVK_LAZY_SYNC` barrier waits) | **No** | Default `v14`, **testable on `v12` via env** | Medium (subqueue sync) | **Very high GPU/CSF** in multi-pass games |
| `0063` (skip empty tiles in no-attachment passes) | **No** | Guard `PAN_ARCH >= 14`, generic logic | Low-medium | High only in no-attachment passes |
| `0068` (multi-draw tess arena) | **Partial** (`use_tess_arena` at `cmd_draw.c:4497`) | Yes | Medium | Tess-heavy workloads only |
| `0070` (`tess_fast.cl` 8192 patches) | **No** | Yes (needs adaptation) | Medium | Heavy tessellation only |
| `0079` (`PREPASS_INTERSECT` depth preload) | **No** | **No** (`v13+`) | — | Not applicable as-is to `v12` |
| `0082` (skip `setup_tiler_oom_ctx` on clear-only) | **No** | Yes | Very low | Low-medium CPU/CSF |
| `0083` (leave tex cache inval to FS job) | **No** | **No** (`v13+`) | High on `v12` | Skip |
| `0084` (`allow_merging_workgroups` CS fix) | **Yes** (`panvk_vX_shader.c:2869-2900`) | Yes | — | Included |
| `0086` (don't merge WG with shared/coopmat/subgroup) | **No** | **Yes — real bugfix** (pairs with `0084`) | Very low | Correctness |
| `0087` (`geom_buf` 128 KiB vs 64 KiB) | **No** | Guard `PAN_ARCH >= 14`, easy A/B on `v12` | Low (+64 KiB/queue) | Low-medium GPU (`-2.5%` on G1 Ultra) |
| `0078` (`PANVK_VERTEX_AHEAD`) | **No** | — | Disabled (flashes in emulators) | Do NOT enable by default |

## 2. [`freefrank/mali-g2-panvk`](https://github.com/freefrank/mali-g2-panvk)

| Commit | Already in `v1.2.7-rc12`? | Applies to `v12`? | Risk / coherency | Expected impact |
| :--- | :--- | :--- | :--- | :--- |
| `5322cb8f` (latency reorder FS) | **No** | Behind `PAN_G2_LATENCY` (`v15`); portable as knob | Medium (watch reg pressure) | Medium GPU (~`-4%` frame time in Tiny Glade) |
| `22bca752` (uniform atomics + CS latency + inline small fill) | **No** | `nir_opt_uniform_atomics` & inline fill portable (`v15` guard needs adapting) | Low-medium | Medium in compute / small fills |
| `029a116d` (multi-draw indirect FAU from `tls` pool) | **No** | Yes | Very low | High CPU in indirect draws (`-37%` cycles) |

## 3. [`zenithblue-oss/panvk-kbase-android`](https://github.com/zenithblue-oss/panvk-kbase-android/tree/main/patches/mesa-27)

| Patch | Already in `v1.2.7-rc12`? | Applies to `v12`? | Risk / coherency | Expected impact |
| :--- | :--- | :--- | :--- | :--- |
| `0032` (sampler LOD bias on explicit gradients `v12+`) | **No** (`pan_nir_lower_tex.c:578-583`) | Yes | Very low | Visual correctness (mipmaps / DXVK) |
| `0033` (sampler `minLod` clamp on explicit gradients `v9+`) | **No** (`pan_nir_lower_tex.c:578-583`) | Yes | Very low | Visual correctness (`textureGrad`) |
| `0039` (gralloc fallback when ION returns `ENOTTY`) | **No** | Old 4.19 kernels without `/dev/dma_heap` | Low | Not needed on MT6899 Android 17 |

## Recommended `v1.2.8` Batch (to build & test on the ADB PC)

1. **Correctness:** Danish `0086`, ZenithBlue `0032`, `0033`.
2. **C compiler codegen (`bifrost_compile`, no Kraid):** Danish `0032`, `0033`, `0041`, `0042`, `0072` (watch cold compile times on heavy BOTW shaders).
3. **CPU + VRAM + CSF:** Danish `0029`, `0031`, `0047`, `0082`, `0087` (A/B knob), `0048` (safe `ENOTTY` fallback), and `freefrank 029a116d`.
4. **Env-gated A/B:** Danish `0038` (`PANVK_LAZY_SYNC=1`) and `0044` (`PANVK_LINK_VARYINGS=1` on `v12`).
