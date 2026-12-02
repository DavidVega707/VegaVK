# Plan Maestro de Compilación e Investigación: PanVK Custom para POCO X7 Pro (Mali-G720 MC7) en Linux

Este documento recopila **todos los datos reales de hardware, reportes de prueba Vulkan (`FauxVkTest` / `FauxVkDB`), parches de Mesa/PanVK y el plan paso a paso** para compilar en tu **Antigravity de Linux** un driver `libvulkan_panfrost.so` a medida para **Mali-G720 MC7 (`mt6899` / `mali_kbase r49`)** que supere a los builds públicos actuales y cuente además con tu propia sonda/suite de pruebas nativa para las ~45 funciones que `FauxVkTest` aún marca como `untested`.

---

## 1. Ficha Exacta de Hardware y Kernel (Sondeada en Vivo por ADB)

* **Dispositivo:** Xiaomi / POCO X7 Pro (`model: 2412DPC0AG`, `product: rodin_global`)
* **SoC:** MediaTek Dimensity 8400-Ultra (`mt6899`, 8 núcleos ARM64: `4×2.10 GHz + 3×3.00 GHz + 1×3.25 GHz`)
* **GPU:** ARM **Mali-G720 MC7** (`vendor_id: 0x13b5`, `device_id: 0xc8700010`, arquitectura **5th Gen Valhall CSF**, `PAN_ARCH = 12`)
* **RAM física:** `11,312 MB` (~12 GB LPDDR5X)
* **Sistema Operativo:** Android 16 (`SDK 36`, HyperOS `OS3.0.304.0.WOJMIXM`)
* **Kernel:** `Linux 6.6.118-android15-8` (`aarch64`, páginas de **4K**)
* **Módulo GPU del kernel:** **`mali_kbase_mt6899_r49`** (`v1.r49p1-03bet0`)
* **Nodo de dispositivo:** `/dev/mali0` con permisos **`crw-rw-rw-` (`0666`)** — accesible directamente desde espacio de usuario sin root.
* **Driver de sistema:** `Mali-G720 MC7` (`v1.r49p1-03bet0`, Vulkan `1.3.278`, 150 extensiones, `textureCompressionBC = unsupported`).
* **Binarios stock accesibles por ADB sin root (`-rw-r--r--`):**
  * `/vendor/lib64/egl/mt6899/libGLES_mali.so` (52.3 MB)
  * `/vendor/lib64/hw/mt6899/vulkan.mali.so` (133 KB)
  * `/vendor/lib64/hw/mt6899/mapper.mediatek.so` y `android.hardware.graphics.allocator-V2-mediatek.so` (útiles para verificar compatibilidad gralloc/AFBC de MediaTek `mt6899`).

---

## 2. Matriz Real de los 7 Drivers Probados en Este Equipo (`reports/raw_json/`)

Resumen exacto calculado sobre los reportes exportados de `FauxVkTest` (Features + Core):

| Driver probado | Base Mesa / Commit | Extensiones | **PASS** | **FAIL** | `Unsup` | `Untested` | `textureCompressionBC` | `nullDescriptor` | `vp_index_draw_memory` |
| :--- | :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **`panvk_faux123_v1.1.9`** *(Líder actual)* | Mesa 26.3 (`git-609e653f61`) | 182 | **71** (`30+41`) | **3** | 36 | 45 | ✅ **PASS** (`BC1+BC3`) | ❌ fail (`0,255,0,255`) | ❌ **113,171 KiB/draw** (~110 MB!) |
| **`PanVK-G925-v0.0.1-bc-mip`** *(Mesa 27)* | Mesa 27.0 (`git-e2d83eff1c`) | **200** | **65** (`29+36`) | **7** | **35** | **46** | ❌ fail (`BC1+BC3`) | ✅ **PASS** (`0,0,0,0`) | ✅ **38 KiB/draw** (3000× menos!) |
| **`mali-panvk-27.0.0-devel-r10`** | Mesa 27.0 (`git-58f2c55854`) | 186 | **63** (`28+35`) | **5** | 43 | 40 | ❌ *(solo `BC3`; `BC1` PASS)* | ❌ fail | ✅ pass |
| **`Mesa-PanVK-Android-v26.3.1`** | Mesa 26.3 (`git-795ca7ff3e`) | 188 | **62** (`28+34`) | **10** | 36 | 45 | ❌ fail (`BC1+BC3`) | ❌ fail | ❌ fail |
| **`PanVK-G720-0.1.0-beta.2`** | Mesa 26.3 | 164 | **59** (`26+33`) | **7** | 53 | 34 | ⚪ unsupported | ❌ fail | ✅ pass |
| **`system`** *(MediaTek `r49p1`)* | Stock Vulkan `1.3.278` | 150 | **58** (`19+39`) | **1** | 63 | 33 | ⚪ unsupported | ⚪ unsupported | ✅ pass |
| **`Mesa.26.3.0-panvk.8`** *(MineGraph)* | Mesa 26.3 | 189 | **52** (`18+34`) | **20** | 36 | 45 | ❌ fail (`BC1+BC3`) | ❌ fail | ❌ fail *(rompe 10 dynamic states)* |

> **Dato adicional de FauxVkDB (`https://fauxvkdb.canonspike.com/gpu/13b5-c8700010`):**
> * `panvk_faux123_v1.1.8` (`git-b50c318cbc`) logra **72/72 PASS** en reportes anteriores y ~10% más puntaje de velocidad que `v1.1.9` porque los 2 nuevos tests de estrés (`stress.vp_index_draw_memory` y `core.gs_side_effect_passthrough`) no estaban en la versión previa del harness.
> * **`Pankv-G615-v1.0.0`** (`PAN_ARCH=11`) no inicializó en `Mali-G720` (`PAN_ARCH=12`).

---

## 3. El Hallazgo Clave (Por Qué Tu Compilación en Linux Puede Superar a Todos)

Cruzando `panvk_faux123_v1.1.9` contra `PanVK-G925 (Mesa 27.0 git-e2d83eff1c)`:

### A. Los 3 únicos fallos de `panvk_faux123_v1.1.9` (y evidencia exacta):
1. **`VK_EXT_robustness2.nullDescriptor` (`core.null_combined_image_sampler`):**
   * En `faux123_v1.1.9` devolvió `0,255,0,255` en lugar de ceros.
   * En **`Mesa 27.0 (git-e2d83eff1c)`** devolvió **`0,0,0,0` → PASS**.
2. **`stress.vp_index_draw_memory` (¡Fuga/inflado grave de memoria!):**
   * En `faux123_v1.1.9` consumió **`113,171 KiB` (~110.5 MB)** por cada draw adicional con `viewport_index` en el mismo command buffer (límite: `8,192 KiB`).
   * En **`Mesa 27.0 (git-e2d83eff1c)`** consumió apenas **`38 KiB`** (mediana) → **PASS** (corrige un consumo enorme de RAM en juegos reales como *Slime Rancher 2*!).
3. **`core.gs_side_effect_passthrough`:**
   * En `faux123_v1.1.9` el render y los datos fueron **100% correctos**, pero tardó **`724,470 µs` (724 ms)** frente al límite de `36,050 µs` (36 ms) — regresión de rendimiento en Geometry Shaders con side-effects.

### B. Las 6 victorias que `panvk_faux123_v1.1.9` SÍ pasa y que `Mesa 27.0 (e2d83eff1c)` falla:
1. **`VkPhysicalDeviceFeatures.textureCompressionBC`** (`bc1_decode` + `bc3_decode` — **crítico para DXVK**; sin esto se dispara la RAM y caen los FPS).
2. **`compat.nested_map`**
3. **`push.max_combined_image_samplers`**
4. **`core.mrt_partial_kill`**
5. **`stress.many_command_buffers_one_submit`**
6. **`compat.texel_buffer_type_punning`**
*(Además, en `e2d83eff1c` falló `wsi.present_wait` al anunciar `VK_KHR_present_wait` sin soporte completo en WSI Android kbase → desactivar `VK_KHR_present_wait`/`present_wait2` si no pasa el test WSI).*

### C. 18 extensiones nuevas que añade Mesa 27.0 (`e2d83eff1c`) sin perder ninguna de `faux123`:
`VK_KHR_depth_clamp_zero_one`, `VK_KHR_maintenance10`, `VK_KHR_maintenance11`, `VK_KHR_present_id`, `VK_KHR_present_id2`, `VK_KHR_present_wait`, `VK_KHR_present_wait2`, `VK_KHR_robustness2`, `VK_KHR_swapchain_maintenance1`, `VK_EXT_device_fault`, `VK_EXT_frame_boundary`, `VK_EXT_image_compression_control_swapchain`, `VK_EXT_pipeline_protected_access`, `VK_EXT_present_timing`, `VK_EXT_subpass_merge_feedback`, `VK_EXT_vertex_attribute_robustness`, `VK_ANDROID_external_format_resolve`, `VK_INTEL_shader_integer_functions2`.

**Objetivo de compilación en Linux:** Base **Mesa 27.0 + KMD `kbase` (`PAN_ARCH=12`, `mt6899 r49`)** + parches de `BC1–BC7` (transcodificación GPU funcional) + los 5 fixes de core (`nested_map`, `max_combined_image_samplers`, `mrt_partial_kill`, `many_command_buffers_one_submit`, `texel_buffer_type_punning`) → meta: **73–74 PASS / 0 FAIL** con ~198–200 extensiones y **38 KiB/draw** en `vp_index` (adiós al leak de 110 MB/draw).

---

## 4. Repositorios Upstream y Parches de Referencia Verificados

| Repositorio | Qué extraer / estudiar para Linux |
| :--- | :--- |
| `https://github.com/zenithblue-oss/panvk-kbase-android` | `scripts/build-android.sh`, `patches/csf-v11/` (`022-bc-gpu-decode-emulation.patch`, `039-bc-gpu-decode-default.patch`, `040-bc-zero-initialized-decode.patch`, `108-emulate-bc-unless-every-bc-format-is-native.patch`, `062/063` robust SSBO), capa `kbase` universal v6–v14. |
| `https://github.com/JimVulkan/mali-panvk` | Mesa `27.0.0-devel`, `build.sh`, `src/panfrost/vulkan/panvk_bc_emu.c` + `src/compiler/glsl/bc_decoder.glsl` (ya pasa `bc1_decode` en G720), configuración `KHR_robustness2` / `nullDescriptor` para `PAN_ARCH >= 9`. |
| `https://github.com/faux123/panvk-faux123-driver-ace` (y `-pixel7`) | Referencia del build `v1.1.9` (`git-609e653f61`) que pasa `textureCompressionBC` (BC1+BC3) y los 5 core fixes en G720. |
| `https://github.com/adesyaefull/panvk-kbase-android-g925-release` | Mesa `27.0.0-devel` (`git-e2d83eff1c`) donde `nullDescriptor` (`0,0,0,0`) y `stress.vp_index_draw_memory` (`38 KiB`) pasan en tu POCO X7 Pro. |
| `https://github.com/wonderkast02/panvk-g720-kbase-csf` | Referencia específica para `Mali-G720` CSF sobre `mali_kbase`. |
| `https://github.com/BkaNeko/panvk-mtk-driver` | `patches/panvk_mtk.patch` (arreglos específicos de MediaTek gralloc AFBC y CSF kick race). |
| `https://github.com/GunaCharanTeja/panvk-kbase-android` | Parches `212–219` de transcodificación BC1–3→ETC2, BC4/5→EAC, BC6H/BC7→ASTC 4×4 en tamaño de bloque nativo (ahorra mucha VRAM/RAM). |

---

## 5. Plan Detallado de Compilación Paso a Paso (En Linux)

### Fase 0 — Preparar el entorno en Linux
1. **Herramientas base (Ubuntu/Debian/Arch):**
   * `git`, `meson` (>= 1.4), `ninja`, `python3`, `python3-mako`, `python3-yaml`, `bison`, `flex`, `glslang-tools`, `spirv-tools`, `pkg-config`, `clang`, `lld`, `llvm-dev`, `libclang-dev`, `libclc-dev`, `libspirv-llvm-translator-dev`, `cmake`, `zip`, `android-tools-adb`.
   * **Android NDK r27c (o r28):** descargar el NDK oficial de Linux (`ANDROID_NDK_HOME=$HOME/android-ndk-r27c`).
2. **Compilar herramientas host de Mesa (obligatorio para cross-compile Android):**
   * Compilar en host x86_64 `mesa_clc` y `panfrost_compiler` (`-Dmesa-clc=enabled -Dinstall-mesa-clc=true -Dinstall-precomp-compiler=true -Dvulkan-drivers=panfrost -Dgallium-drivers=`) y añadirlos al `$PATH` para pasar `-Dmesa-clc=system -Dprecomp-compiler=system` al build de Android.

### Fase 1 — Sonda Directa de Hardware en tu POCO X7 Pro (`/dev/mali0` `r49`)
Antes de tocar el driver, compila con NDK un binario C mínimo (`mali_r49_probe`, ~100 líneas) y ejecútalo en `/data/local/tmp/` vía ADB:
1. Abre `/dev/mali0` (`O_RDWR | O_CLOEXEC`).
2. Ejecuta `KBASE_IOCTL_VERSION_CHECK` (o `VERSION_CHECK_RESERVED` de `r49`) y `KBASE_IOCTL_GET_GPUPROPS`.
3. Registra los valores reales de **tu** `mali_kbase_mt6899_r49`:
   * `GPU_ID` / `ARCH_ID` (confirmar v12 / G720 CSF), `SHADER_PRESENT` (máscara de los 7 cores MC7), `L2_FEATURES`, `TEXTURE_FEATURES_0..2` (qué formatos nativos reporta realmente tu chip: ASTC, ETC2, EAC, BC), `MEM_FEATURES`, `COHERENCY_FEATURES`, `CSF_VERSION`.
   * Guarda la salida como `hardware_mt6899_r49.json` para no depender de suposiciones de otros teléfonos.

### Fase 2 — Construir el Árbol de Mesa 27.0 + Parches Combinados
1. Clona `Mesa 27.0` desde el commit base que ya pasó `nullDescriptor` y `vp_index_draw_memory` (`e2d83eff1c` o el HEAD de `JimVulkan/mali-panvk` / `zenithblue-oss/panvk-kbase-android` migrado a Mesa 27).
2. Aplica en rama limpia (`git checkout -b panvk-g720-mt6899`):
   * **Bloque 1 — Soporte `kbase` CSF v12 (`r49`):** verificar compatibilidad de `kbase_kmod.c` contra la versión exactísima de ioctls arrojada por `mali_r49_probe` en la Fase 1 + parche MTK gralloc/CSF (`BkaNeko/panvk_mtk.patch` si aplica).
   * **Bloque 2 — `textureCompressionBC` (BC1–BC7) funcional:** integrar el decodificador/transcodificador GPU (`BC1–3→ETC2`, `BC4/5→EAC`, `BC6H/BC7→ASTC 4×4` o plano oculto `bc_decoded` verificado contra `bc1_decode` y `bc3_decode`), activado por defecto con `108-emulate-bc-unless-every-bc-format-is-native.patch`.
   * **Bloque 3 — Corrección de los 5 Core Fails de Mesa 27.0:**
     * `compat.nested_map` (tracking/refcount de mapeos `vkMapMemory` anidados/solapados en `kbase` BOs).
     * `compat.texel_buffer_type_punning` (reinterpretar vistas de formato en texel buffers sin corromper descriptor).
     * `core.mrt_partial_kill` (manejo de `discard`/kill parcial en múltiples render targets en NIR/Bifrost-Valhall).
     * `push.max_combined_image_samplers` (límite real reportado vs asignado en descriptor set / push descriptors).
     * `stress.many_command_buffers_one_submit` (batching / chunking de command streams CSF en `kbase` al superar el límite de buffers por submit).
   * **Bloque 4 — `nullDescriptor` y `vp_index_draw_memory`:** conservar intacta la ruta de Mesa 27.0 que ya dio `nullDescriptor = PASS (0,0,0,0)` y `vp_index = 38 KiB/draw`, y comprobar si `VK_KHR_present_wait` debe quedar desactivado en Android WSI hasta pasar `wsi.present_wait`.

### Fase 3 — Cross-Compilación con Meson + Android NDK
Usa un `android-aarch64.cross` apuntando a `aarch64-linux-android35-clang` / `clang++` del NDK y configura Meson:
```bash
meson setup build-g720 \
  --cross-file android-aarch64.cross \
  -Dbuildtype=release \
  -Db_ndebug=true \
  -Dplatforms=android \
  -Dplatform-sdk-version=35 \
  -Dandroid-stub=true \
  -Dandroid-strict=false \
  -Dgallium-drivers= \
  -Dvulkan-drivers=panfrost \
  -Dpanfrost-kmds=kbase \
  -Dmesa-clc=system \
  -Dprecomp-compiler=system \
  -Dopengl=false \
  -Degl=disabled \
  -Dgles1=disabled \
  -Dgles2=disabled \
  -Dglx=disabled \
  -Dgbm=disabled \
  -Dllvm=disabled \
  -Dlibunwind=disabled \
  -Dzstd=disabled \
  -Dcpp_link_args=-static-libstdc++

ninja -C build-g720 src/panfrost/vulkan/libvulkan_panfrost.so
```
Verifica dependencias del `.so` compilado (`llvm-readelf -d libvulkan_panfrost.so`): solo deben aparecer librerías estándar de Android (`libc.so`, `libm.so`, `libdl.so`, `liblog.so`, `libnativewindow.so`, `libsync.so`, `libz.so` — **nada** de `libc++_shared.so` ni libs del host).

### Fase 4 — Empaquetado Automático Dual (Adrenotools + GameHub)
Genera automáticamente **dos `.zip`** por cada build con `meta.json` válido (`schemaVersion: 1`, `minApi: 35`):
1. **`PanVK-G720-mt6899-<ver>-adrenotools.zip`** → contiene `meta.json` (`libraryName: "libvulkan_panfrost.so"`) + `libvulkan_panfrost.so` (para `FauxVkTest`, Winlator, Bannerlator).
2. **`PanVK-G720-mt6899-<ver>-gamehub.zip`** → contiene `meta.json` (`libraryName: "libvulkan_freedreno.so"`) + el mismo `.so` renombrado a `libvulkan_freedreno.so` (para GameHub).

### Fase 5 — Cómo Construir Tu Propio Test Mejor que `FauxVkTest` (Para los 45 Bits `untested`)
Aunque no tengamos el código fuente de `FauxVkTest`, **Vulkan es un estándar abierto**: en Linux con el mismo NDK puedes compilar un binario nativo ARM64 (`vk_probe_g720`) que cargue directo tu `libvulkan_panfrost.so` con `dlopen()` (¡sin siquiera instalar una APK!), ejecute shaders SPIR-V offscreen en `/data/local/tmp/` por ADB y valide lo que `FauxVkTest` **NO prueba**:

#### Los 45 bits actualmente `untested` en `panvk_faux123_v1.1.9` (ordenados por impacto real en DXVK / Juegos PC):
1. **Prioridad Alta (críticos para DXVK / Unity / Unreal / *Slime Rancher 2*):**
   * `VkPhysicalDeviceFeatures`: `independentBlend`, `dualSrcBlend`, `samplerAnisotropy`, `robustBufferAccess`, `fragmentStoresAndAtomics`, `vertexPipelineStoresAndAtomics`, `fullDrawIndexUint32`, `imageCubeArray`, `depthBiasClamp`, `depthBounds`, `shaderClipDistance`, `shaderCullDistance`, `shaderImageGatherExtended`, `shaderStorageImageExtendedFormats`, `shaderStorageImageReadWithoutFormat`, `shaderStorageImageWriteWithoutFormat`, `shaderSampledImageArrayDynamicIndexing`, `shaderStorageBufferArrayDynamicIndexing`, `shaderStorageImageArrayDynamicIndexing`, `shaderUniformBufferArrayDynamicIndexing`.
   * Extensiones: `VK_EXT_custom_border_color.customBorderColorWithoutFormat`, `VK_EXT_depth_bias_control.depthBiasControl` / `depthBiasExact`, `VK_EXT_inline_uniform_block.descriptorBindingInlineUniformBlockUpdateAfterBind`, `VK_EXT_transform_feedback.geometryStreams`.
2. **Prioridad Media (shaders avanzados / emuladores Switch & DX12):**
   * `VkPhysicalDeviceFeatures`: `shaderInt16`, `shaderInt64`, `logicOp`, `fillModeNonSolid`, `sampleRateShading`, `alphaToOne`, `wideLines`, `variableMultisampleRate`, `pipelineStatisticsQuery`, `shaderTessellationAndGeometryPointSize`.
   * Extensiones: `VK_KHR_shader_atomic_int64.shaderSharedInt64Atomics`, `VK_EXT_border_color_swizzle.borderColorSwizzleFromImage`, `VK_EXT_extended_dynamic_state2.extendedDynamicState2PatchControlPoints`, `VK_EXT_extended_dynamic_state3` (`AlphaToCoverageEnable`, `AlphaToOneEnable`, `ConservativeRasterizationMode`, `DepthClipEnable`, `LineRasterizationMode`, `RasterizationSamples`, `SampleMask`).
3. **Pruebas extra que `FauxVkTest` tampoco mide bien:**
   * **Decodificación `BC4`, `BC5`, `BC6H` y `BC7`** (`FauxVkTest` solo valida `BC1` y `BC3`; *Slime Rancher 2* y juegos modernos usan muchísimo `BC5` para normales y `BC7` para albedo!).
   * **Benchmark de memoria real bajo `viewport_index` y subida continua de texturas BC7** (para garantizar que la RAM en el POCO X7 Pro no se dispare al 96%).

### Fase 6 — Ciclo de Validación Rápida por ADB
1. `adb push build-g720/PanVK-G720-mt6899-*.zip /sdcard/PanVK_Custom/`
2. Correr `adb shell /data/local/tmp/vk_probe_g720 /data/local/tmp/libvulkan_panfrost.so` → validación automática en 10 segundos de `BC1/BC3/BC5/BC7`, `nullDescriptor`, `vp_index`, `gs_side_effect` y los bits `untested`.
3. Correr `FauxVkTest` en el celular, exportar el JSON y ejecutar `python3 scripts/compare_reports.py reports/raw_json/` para comparar automáticamente contra `panvk_faux123_v1.1.9` y `PanVK-G925`.
4. Probar el `.zip` de GameHub en *Slime Rancher 2* midiendo FPS y % de RAM.

---

## 6. Prompt Listo para Pegar en tu Antigravity de Linux

Copia esta carpeta completa (`panvk_g720_linux_kit`) a tu Linux, ábrela como workspace en tu Antigravity de Linux y pégale esto:

> Lee `PLAN_COMPILACION_PANVK_G720_LINUX.md` y ejecuta `python3 scripts/compare_reports.py reports/raw_json/` para cargar todo el contexto de mi POCO X7 Pro (`2412DPC0AG`, `mt6899`, Mali-G720 MC7 `PAN_ARCH=12`, kernel `6.6.118`, `mali_kbase_mt6899_r49`, Android 16 / SDK 36). Empieza por la **Fase 0 y Fase 1**: verifica si tengo Android NDK, Meson, Ninja y ADB instalados en este Linux; inspecciona también mi driver stock (`/vendor/lib64/hw/mt6899/vulkan.mali.so`, `libGLES_mali.so` y `mapper.mediatek.so`, todos legibles sin root) como referencia de hardware/gralloc `mt6899`, y compila primero la sonda nativa `mali_r49_probe` + el mini-harness `vk_probe_g720` (en modo A/B comparando mi driver stock `r49p1`, `panvk_faux123_v1.1.9` y nuestros nuevos builds en `BC1/BC3/BC5/BC7` y los bits `untested` directamente por ADB en `/data/local/tmp/`) antes de armar el árbol de Mesa 27.0 con los parches combinados de `faux123`/`zenithblue`/`JimVulkan`.
