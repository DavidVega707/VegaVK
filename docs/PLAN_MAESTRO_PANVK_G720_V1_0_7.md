# Plan Maestro Persistente — PanVK Mali-G720 MC7 (`v1.0.7`: Base + Experimentales)

> [!IMPORTANT]
> Este documento es la **fuente única de verdad** del proyecto para que, aunque se compacte el contexto o se abra una nueva sesión, sepamos exactamente el entorno, rutas, comandos, ramas, features implementadas, pruebas en vivo por ADB y próximos pasos.

---

## 1. Entorno Verificado (100% Operativo)

| Componente | Ruta / Valor Verificado | Notas Clave |
| :--- | :--- | :--- |
| **WSL2 Distro (default)** | `Gentoo` (`C:\WSL\Gentoo`, usuario `dcortez`) | NVMe interno, `gcc 16.2.1`, `meson 1.12.1`, `ninja 1.13.2`, `rustc 1.98.1`, `cargo 1.98.1`, `bindgen 0.72.1`, `clang 22.1.8`, `libclc 22.1.8`, `spirv-llvm-translator 22.1.6`, `glslang` |
| **RAM WSL2** | `3.7 GiB` RAM + `1.0 GiB` Swap | **Regla obligatoria:** compilar `build-android` con **`ninja -j4`** (8 `panfrost_compile` en paralelo disparan OOM `code=137`) |
| **Android NDK** | `/home/dcortez/android-ndk-r27c` | Cross-compile `aarch64-linux-android31-clang` + `llvm-strip` |
| **Proyecto en Gentoo** | `/home/dcortez/panvk_g720_linux/` | Repo Mesa: `/home/dcortez/panvk_g720_linux/src/mali-panvk` (`origin: JimVulkan/mali-panvk`) |
| **Teléfono (ADB Wi-Fi)** | `192.168.1.23:38511` (`rodin_global` / `2412DPC0AG`) | **POCO X7 Pro**, Dimensity 8400-Ultra (`mt6899`), **Mali-G720 MC7 (`PAN_ARCH=12`)**, `mali_kbase_mt6899_r49` |
| **Acceso GPU en vivo** | `/dev/mali0` (`crw-rw-rw-`, `0666`) | Lectura y escritura directa sin root |
| **Suites de prueba en cel** | `/data/local/tmp/vk_probe_g720` (25 tests) y `/data/local/tmp/vk_probe_g720_v2` (features `v1.0.7`) | Fuente en `/home/dcortez/panvk_g720_linux/probes/vk_probe_g720_v2.c` + `vk_probe_v2_shaders.h` |
| **ZIPs listos en Windows** | `C:\Users\David\Downloads\PanVK-G720-mt6899-v1.0.7-*.zip` | Formato estándar único (`meta.json` + `libvulkan_panfrost.so` + `NOTICE.txt`). No generar variantes `-adrenotools`/`-gamehub` salvo petición explícita. |

### Flujo Estándar de Compilación → Despliegue → Prueba
```bash
cd /home/dcortez/panvk_g720_linux/src/mali-panvk
export PATH="/usr/lib/llvm/22/bin:/usr/sbin:/usr/bin:/sbin:/bin:$PWD/build-host/bin"
export PKG_CONFIG_PATH="/usr/lib/llvm/22/lib64/pkgconfig"
ninja -C build-android -j4 src/panfrost/vulkan/libvulkan_panfrost.so
cp build-android/src/panfrost/vulkan/libvulkan_panfrost.so /tmp/libvulkan_test.so
/home/dcortez/android-ndk-r27c/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-strip --strip-unneeded /tmp/libvulkan_test.so
```
```powershell
adb -s 192.168.1.23:38511 push \\wsl.localhost\Gentoo\tmp\libvulkan_test.so /data/local/tmp/libvulkan_custom.so
adb -s 192.168.1.23:38511 shell "/data/local/tmp/vk_probe_g720 /data/local/tmp/libvulkan_custom.so"
adb -s 192.168.1.23:38511 shell "/data/local/tmp/vk_probe_g720_v2 /data/local/tmp/libvulkan_custom.so"
```

---

## 2. Ramas y Estado Actual de Desarrollo (`v1.0.7`)

### Rama 1 — `v1.0.7-base` (Estable — Commit `a12b899`, 0 regresiones)
- [x] **B1.** Rama `v1.0.7-base` creada desde `457d7f7` (`v1.0.6-exp` intacta).
- [x] **B2 (`4813772`).** `extendedDynamicState3DepthClipNegativeOneToOne = true` — verificado en GPU (`z=-0.5`: clipped en `false` → `0`, visible en `true` → `255`).
- [x] **B3 (`0f07cf3`).** `extendedDynamicState2PatchControlPoints = true` — verificado en tessellation shader con override dinámico a `3` control points (`rgba=[0,255,0,255]`).
- [x] **B4 (`474872f`).** `shaderResourceMinLod = true` + bugfix `.lower_txd_clamp = true` en `pan_preprocess_nir` (`src/panfrost/compiler/pan_compiler.c`) — verificado con `textureGradClampARB` (`minLod=0` → mip0 rojo, `minLod=1` → mip1 verde).
- [x] **B5 (`a12b899`).** Barrera post-transcodificación acotada `bc_emu_post_barrier` (`COMPUTE -> ALL_COMMANDS READ`) en `panvk_vX_cmd_meta.c`.
- [x] **Descartados en `base` tras auditoría (riesgos reales):** `extendedDynamicState3ProvokingVertexMode` (patching FBD unidireccional `UNSET->NO` en CSF), `shaderOutputViewportIndex` (rompería `stress.vp_index_draw_memory = 0 KiB/draw`), `memoryMapRangePlaced` (`EXT_map_memory_placed` ya activo; `RangePlaced` no soportado por tracking whole-BO).
- [x] **B6.** Empaquetado dual en `C:\Users\David\Downloads\PanVK-G720-mt6899-v1.0.7-base-adrenotools.zip` y `-gamehub.zip` (**`4.48 MB`** c/u).

---

### Rama 2 — `v1.0.7-exp-frontier` (Experimental 1 — Commit `c9a37a0`, `191` extensiones)
- [x] **F1 (`2f4b07f`).** **Float32 AtomicAdd + AtomicMinMax** (`VK_EXT_shader_atomic_float` + `VK_EXT_shader_atomic_float2`):
  - Cableado `bi_atomic_supported` + `nir_lower_atomics` CAS-loop en `src/panfrost/compiler/bifrost/bifrost_nir.c` después de `pan_nir_lower_image`.
  - **Prueba en vivo (`/dev/mali0`):** `exp.f32_atomic_add : PASS` (`512` hilos globales → `256.00`, `64` hilos shared → `16.00`).
- [x] **F2 (`363c538`).** **`VK_EXT_shader_object`** en Valhall (`PAN_ARCH >= 9`):
  - Guard `ctx->state` NULL en `panvk_lower_sysvals`, preservación de IDVS + `POLY_REC` para VS desacoplados, guard `VK_NULL_HANDLE` en `panvk_cmd_bind_shaders` y `!vs` en `panvk_cmd_draw`, más `.EXT_shader_object = PAN_ARCH >= 9`, `.shaderObject = PAN_ARCH >= 9`, `.shaderBinaryVersion = 1` y `.extendedDynamicState3TessellationDomainOrigin = true`.
  - Bug cazado en pruebas reales: `panvk_nir_lower_viewport_scissor_fs` no debe correr sin GS (`rects == 0x0` causaba `DATA_INVALID_FAULT` / `DEVICE_LOST`).
  - **Prueba en vivo (`/dev/mali0`):** `exp.shader_object : PASS (rgba=[0,255,0,255])` **y** `vk_probe_g720` **`25/25 PASS`**.
- [x] **F3 (`c9a37a0` — `shaderFloat64`):** Habilitado en Valhall mediante `float64.glsl` compilado a SPIR-V (`gen_float64_spv.py`) + `nir_lower_doubles` (`softfp64`). **Prueba en vivo (`/dev/mali0`):** `exp.f64_math : PASS` y `exp.f64_torture : PASS` (`7/7 PASS` en `vk_probe_g720_v2`, `25/25 PASS` en `vk_probe_g720`).
- [ ] **F4 (Futuro — `depthBounds` & `VK_KHR_ray_query`):** `depthBounds` es factible (~100–150 LOC) pero fuerza `MALI_PIXEL_KILL_FORCE_LATE` y apaga FPK; `VK_KHR_ray_query` requiere >1,500–2,500 LOC (`VK_KHR_acceleration_structure` + `nir_lower_ray_queries`).
- [x] **Empaquetado:** `C:\Users\David\Downloads\PanVK-G720-mt6899-v1.0.7-exp-frontier-adrenotools.zip` y `-gamehub.zip` (**`4.74 MB`** en `dist/`, **`4.6 MiB`**).

> [!CAUTION]
> **Línea roja mantenida:** No implementar `VK_EXT_fragment_shader_interlock` por spinlocks globales (riesgo de deadlock de warps / GPU TDR en `mali_kbase`). Mali-G720 ya expone `VK_EXT_rasterization_order_attachment_access` + `VK_EXT_shader_tile_image`.

---

### Rama 3 — `v1.0.7-exp-kraid` (Experimental 2 — Compilado y Verificado en `/dev/mali0`)
- [x] **`rust-std-1.98.1-aarch64-linux-android`** instalado en `/opt/rust-bin-1.98.1/lib/rustlib/`.
- [x] **Árbol separado `/home/dcortez/panvk_g720_linux/src/wt-kraid`** clonado desde Mesa `main` (`88adccbfe9`) con `src/panfrost/compiler/kraid` + subprojects Rust (`bitflags-2-rs`, `paste-1-rs`, `rustc-hash-2-rs`, `xml-rs`, `syn-2-rs`, `proc-macro2-1-rs`, `quote-1-rs`, `unicode-ident-1-rs`).
- [x] **Porte limpio sobre `wt-kraid`:** `kbase_kmod`, `bc_emu`, `android/gralloc`, `vulkan-android.sym`, fix `SAVE_RESTORE_MAX_OPS 128` en `cs_builder.h`, **`PanVK-G720 MC7`**, **`compat.texel_buffer_punning`** (`PAN_BUF_CVT_TAG_*`), **`core.mrt_partial_kill`** (`color_attachment_written_mask(..., &dyns->cb)`), **`mem.image_padding`** (`pan_mod_interleaved_64k_test_props`), **`variableMultisampleRate`** (`split_render_ctx`), **`shaderResourceMinLod`** (`lower_txd_clamp`), **`extendedDynamicState3DepthClipNegativeOneToOne`**, **Float32 AtomicAdd+MinMax**, **`VK_EXT_shader_object`** (`PAN_ARCH >= 9`), y **`shaderFloat64`** (`gen_float64_spv.py` + `nir_lower_fp64_full_software` en `bifrost_nir.c` y `kraid/compile.rs`).
- [x] **Compilación `-Dpanfrost-rust=true` (`ninja -j2`):** `libvulkan_panfrost.so` (`14 MB` stripped) con símbolos `kraid/*.rs` verificados.
- [x] **Prueba en vivo (`/dev/mali0`):** `PanVK-G720 MC7 | API: 1.4.368 | Exts: 185`. `vk_probe_g720`: **20/20 soportados PASS, 0 FAIL, 0 WARN** (5 UNSUPPORTED por GS/Tess/`vertexPipelineStoresAndAtomics` no portados a `wt-kraid`). `vk_probe_g720_v2`: **6/6 soportados PASS, 0 FAIL** (`minLod_grad`, `DepthClipNeg1To1`, `f32_atomic_add`, `f64_math`, `f64_torture`, `shader_object`; `eds2_PatchControlPoints` SKIP por `tessellationShader=0`).
- [x] **Empaquetado:** `C:\Users\David\Downloads\PanVK-G720-mt6899-v1.0.7-exp-kraid-adrenotools.zip` y `-gamehub.zip` (`4.44 MB` en `Downloads`).

---

### Rama 4 — `v1.0.7-kraid-full` (Experimental 3 / Gran Salto — Commit `7df35d4`, Kraid + Full Features, `191` extensiones)
- [x] **Porte de Kraid Rust directo sobre `mali-panvk` (`v1.0.7-exp-frontier` `c9a37a0`):**
  - Copiados `src/panfrost/compiler/kraid/`, `src/compiler/rust/`, `src/util/rust/` y subprojects Rust desde `wt-kraid` hacia `/home/dcortez/panvk_g720_linux/src/mali-panvk`.
  - Parcheados `meson.build` (`bindgen_c_args`), `src/util/meson.build` (`u_format_gen_h`), `src/util/rust/bindings/lib.rs` (`PIPE_FORMAT_COUNT`), `src/panfrost/compiler/pan_compiler.c` (`USE_KRAID_ALL` activo por defecto) y `src/panfrost/compiler/kraid/nir.rs` (eliminados 3 brazos NIR inexistentes `nir_op_fma_rscale_pan`, `nir_intrinsic_fsin_table_pan`, `nir_intrinsic_fcos_table_pan`).
- [x] **Compilación `-Dpanfrost-rust=true` (`ninja -C build-android-kraid -j2`):** `0` warnings, `0` errors; `libvulkan_panfrost.so` (`21 MB` stripped) con símbolos `kraid/flow.rs`, `opt_var.rs`, `lower_blend_call.rs`, `validate.rs`, `spill.rs` verificados.
- [x] **Prueba en vivo (`/dev/mali0`):**
  - `vk_probe_g720`: **25/25 PASS** (`0 FAIL`, `0 WARN`, `0 UNSUPPORTED`, `Exts: 191`, GS + Tessellation + `vertexPipelineStoresAndAtomics` + `BC1–BC7` + `stress.vp_index_draw_memory = 0 KiB/draw`).
  - `vk_probe_g720_v2`: **7/7 PASS, `SUMMARY: fails=0`** (`minLod_grad`, `DepthClipNeg1To1`, `PatchControlPoints`, `f32_atomic_add`, `f64_math`, `f64_torture`, `shader_object`).
- [x] **Empaquetado:** `C:\Users\David\Downloads\PanVK-G720-mt6899-v1.0.7-exp-kraid-full-adrenotools.zip` y `-gamehub.zip` (`5.25 MB` en `Downloads`).

### Hallazgos RE `vendor_stock` (`libGLES_mali.so` r49p1 / `mapper.mediatek.so`)
- `libGLES_mali.so` (`mali_avalon/r49p1-03bet0`): `base_tiler_heap_init` usa `chunk_size = 0x200000` (2 MiB), `initial_chunks = 1`, `target_in_flight = 0xffff`, y tabla de `group_id` por categoría (`0xae65f0`); `mali-panvk` ya usa `KBASE_MEM_GROUP_VENDOR = 6`, `BASE_MEM_COHERENT_LOCAL`, `BASE_MEM_GROW_ON_GPF`, `BASE_MEM_CSF_EVENT`, `BASE_MEM_UNCACHED_GPU`, y `VK_{KHR,EXT}_global_priority`.
- `mapper.mediatek.so` (`GrallocMapperV5`) y `allocator-V2-mediatek.so`: confirman `MALI_GRALLOC_USAGE_NO_AFBC` y el layout multi-fd que `panvk_android.c` + `vk_android_native_handle_dma_buf_fd` ya manejan.

---

## 3. Bitácora Viva de Builds y Pruebas en Hardware Real (`/dev/mali0` `192.168.1.23:38511`)

| Fecha | Rama | Commit | Exts | `vk_probe_g720` | `vk_probe_g720_v2` | ZIPs en `Downloads` |
| :--- | :--- | :--- | :---: | :---: | :---: | :--- |
| `2026-11-30` | `v1.0.6-exp` | `457d7f7` | 189 | **25/25 PASS** | *(baseline previa)* | `PanVK-G720-mt6899-v1.0.6.5*.zip` |
| `2026-11-30` | **`v1.0.7-base`** | `a12b899` | 189 | **25/25 PASS** | **3/3 PASS** (`minLod_grad`, `DepthClipNeg1To1`, `PatchControlPoints`) | `PanVK-G720-mt6899-v1.0.7-base-{adrenotools,gamehub}.zip` |
| `2026-11-30` | **`v1.0.7-exp-frontier`** | `c9a37a0` | **191** | **25/25 PASS** | **7/7 PASS** (`3/3 base` + `f32_atomic_add` + `f64_math` + `f64_torture` + `shader_object`) | `PanVK-G720-mt6899-v1.0.7-exp-frontier-{adrenotools,gamehub}.zip` |
| `2026-11-30` | **`v1.0.7-exp-kraid`** | `88adccbfe9`+kraid | **185** | **20/20 soportados PASS (0 FAIL / 0 WARN / 5 UNSUP)** | **6/6 soportados PASS (0 FAIL / 1 SKIP)** | `PanVK-G720-mt6899-v1.0.7-exp-kraid-{adrenotools,gamehub}.zip` |
| `2026-11-30` | **`v1.0.7-kraid-full`** | `7df35d4` | **191** | **25/25 PASS (0 FAIL / 0 WARN / 0 UNSUP)** | **7/7 PASS (0 FAIL)** | `PanVK-G720-mt6899-v1.0.7-exp-kraid-full-{adrenotools,gamehub}.zip` |
