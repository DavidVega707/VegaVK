# Plan Maestro `v1.1.0` — PanVK Mali-G720 MC7 (`mt6899` / Dimensity 8400-Ultra)

> [!IMPORTANT]
> Este documento está diseñado para **arrancar una sesión nueva desde cero sin pérdida de contexto**. Contiene el estado verificado del código, rutas exactas, comandos, diagnósticos confirmados, fases de implementación, criterios de verificación en `/dev/mali0` y trampas técnicas ya investigadas para no perder tiempo.

---

## 1. Punto de Partida Verificado (Al cierre de `v1.0.7`)

### Entorno y Reglas Operativas
| Componente | Ruta / Valor Verificado | Regla Obligatoria |
| :--- | :--- | :--- |
| **WSL2 Distro** | `Gentoo` (`C:\WSL\Gentoo`, usuario `dcortez`) | `gcc 16.2.1`, `meson 1.12.1`, `ninja 1.13.2`, `rustc 1.98.1`, `bindgen 0.72.1`, `clang 22.1.8`, `glslang` |
| **RAM WSL2** | `3.7 GiB` RAM + `1.0 GiB` Swap | Compilar C con **`ninja -C build-android -j4`** y Rust/Kraid con **`ninja -C build-android-kraid -j2`** (más hilos causan OOM `code=137`) |
| **Android NDK** | `/home/dcortez/android-ndk-r27c` | `aarch64-linux-android31-clang` + `llvm-strip --strip-unneeded` |
| **Repo principal** | `/home/dcortez/panvk_g720_linux/src/mali-panvk` | Fork sobre `JimVulkan/mali-panvk` (Mesa 27.0.0-devel) |
| **Árbol ref. Mesa main** | `/home/dcortez/panvk_g720_linux/src/wt-kraid` | Clon de Mesa `main` (`88adccbfe9`) con Kraid upstream |
| **Teléfono (ADB Wi-Fi)** | POCO X7 Pro (`2412DPC0AG`, `mt6899`, Mali-G720 MC7, `PAN_ARCH=12`) | `/dev/mali0` (`0666`) acceso directo sin root. Pedir puerto ADB Wi-Fi al iniciar sesión |
| **Suites en teléfono** | `/data/local/tmp/vk_probe_g720` (25 tests) y `/data/local/tmp/vk_probe_g720_v2` (7 tests) | Fuentes en `/home/dcortez/panvk_g720_linux/probes/` |
| **Regla de empaquetado** | `C:\Users\David\Downloads\PanVK-G720-mt6899-*.zip` | **SOLO generar el ZIP normal único** (`meta.json` + `libvulkan_panfrost.so` + `NOTICE.txt`). **NUNCA** generar variantes `-adrenotools` / `-gamehub` salvo que el usuario lo pida explícitamente |

### Estado Exacto de Ramas `v1.0.7`
| Rama | Commit | Compilador | Estado Verificado |
| :--- | :---: | :---: | :--- |
| `v1.0.7-base` | `a12b899` | Bifrost/Valhall (C) | `189` exts, `25/25` + `3/3` PASS |
| **`v1.0.7-exp-frontier`** | `c9a37a0` | Bifrost/Valhall (C) | **`191` exts, `25/25` + `7/7` PASS, `101/101` checks soportados PASS en FauxVkTest (0 fallos, 0 crashes)**. Probado en Mario Kart 8 (Peanuts): `0` fallos en `1566` pipelines |
| **`v1.0.7-kraid-full`** | `e22e468` | **Kraid (Rust)** | **`191` exts (`195` reportadas en FauxVkTest), `25/25` + `7/7` PASS**, incluye fix de `nir_op_fsin`/`nir_op_fcos` (`e22e468`). Pendientes: `4096` cmdbufs (`kbase_kmod.c`) y crash `perf.fb_local_barrier_overdraw` |

### Baseline Real de Velocidad en Frío (`FauxVkTest`, `thermal_status_max: 0`)
| Escena (mediana ms) | `v1.0.6.5` | `v1.0.7-exp-kraid-full` (`03:50Z`) | Meta para `v1.1.0-kraid` |
| :--- | :---: | :---: | :--- |
| `oit_linked_lists` | `21.82 ms` | **`21.63 ms`** (`p95 23.00 ms`) | Mantener `<= 21.6 ms` (bajar spread `<15%`) |
| `subpasses` | `8.71 ms` | `9.05 ms` | Empatar o bajar `<= 8.71 ms` |
| `compute_nbody` | `14.36 ms` | **`14.52 ms`** (`spread 4.1%`) | Empatar o bajar `<= 14.36 ms` |
| `pipeline_barriers` | **`8.26 ms`** | `9.63 ms` (`+1.4 ms`) | Reducir a **`<= 8.26 ms`** |
| `hdr_2160p` (`RGBA16F`) | **`14.45 ms`** | `16.71 ms` (`+2.2 ms`) | Reducir a **`<= 14.45 ms`** |

### Comandos Estándar de Compilación (Gentoo)
```bash
cd /home/dcortez/panvk_g720_linux/src/mali-panvk
export PATH="/usr/lib/llvm/22/bin:/usr/sbin:/usr/bin:/sbin:/bin:/opt/rust-bin-1.98.1/bin:$PWD/build-host/bin"
export PKG_CONFIG_PATH="/usr/lib/llvm/22/lib64/pkgconfig"

# Para rama Frontier (C):
ninja -C build-android -j4 src/panfrost/vulkan/libvulkan_panfrost.so

# Para rama Kraid (Rust + C):
ninja -C build-android-kraid -j2 src/panfrost/vulkan/libvulkan_panfrost.so

# Strip antes de push / empaquetar:
cp build-android-kraid/src/panfrost/vulkan/libvulkan_panfrost.so /tmp/libvulkan_test.so
/home/dcortez/android-ndk-r27c/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-strip --strip-unneeded /tmp/libvulkan_test.so
```

---

## 2. Arquitectura Objetivo de `v1.1.0`

Crear dos ramas limpias sobre los commits verificados:
1. **`v1.1.0-frontier`** (desde `v1.0.7-exp-frontier` `c9a37a0`): versión principal de máxima estabilidad con todos los parches de `kbase`, `AFBC`, `depthBounds` y compilador clásico.
2. **`v1.1.0-kraid`** (desde `v1.0.7-kraid-full` `e22e468`): unifica todos los avances de `v1.1.0-frontier` + compilador Rust **Kraid** estabilizado y optimizado.
3. *(Opcional experimental)* **`v1.1.0-exp-sparse`**: rama aislada para el prototipo de `sparseBinding` sobre `KBASE_IOCTL_MEM_ALIAS` hasta validar estabilidad total.

---

## 3. Fases de Implementación Detalladas

### Fase 1 — Estabilidad Total CSF y Paridad Kraid (Prioridad Crítica)

#### 1.1 Fix definitivo de `stress.many_command_buffers_one_submit` (`4096` command buffers)
- **Problema confirmado:** En FauxVkTest (`report-fe4cf7b79a40`), enviar `4096` command buffers en un solo `vkQueueSubmit` devolvió `VK_ERROR_DEVICE_LOST` (`-4`).
- **Causa raíz localizada:** En `src/panfrost/lib/kmod/kbase_kmod.c`:
  - Línea `2337`: `#define KBASE_CSF_RING_SIZE (64 * 1024)` (`65,536` bytes).
  - Líneas `3028–3037`: `pan_kmod_kbase_csf_submit` emite `3 × 8 = 24 bytes` (`MOVE48`, `MOVE32`, `CALL`) por cada command buffer **antes** de actualizar `r->input[0]` y lanzar `KBASE_IOCTL_CS_QUEUE_KICK` (líneas `3075–3080`).
  - `4096 × 24 = 98,304 bytes (96 KiB) > 64 KiB`, por lo que `kbase_csf_ring_reserve` nunca puede avanzar y falla.
- **Implementación:**
  1. **Nivel 1 (rápido):** Subir `KBASE_CSF_RING_SIZE` a `(256 * 1024)` (o validar el límite máximo aceptado por `KBASE_IOCTL_CS_QUEUE_REGISTER` en `mali_kbase_mt6899_r49`).
  2. **Nivel 2 (definitivo, sin límite):** Cuando la cantidad de `CALL`s de una cola en `pan_kmod_kbase_csf_submit` supere `KBASE_CSF_RING_SIZE / 2`, escribir los `MOVE48 + MOVE32 + CALL` en un **buffer CS indirecto** (chunked) y emitir un único `CALL` en el ring principal `g->ring[q]` (liberando ese BO en el callback de finalización de `sub`). Así soporta `4096`, `16384` o más command buffers sin tocar el tamaño del ring.
- **Verificación:**
  - Añadir test `exp.many_cmdbufs_4096` a `/home/dcortez/panvk_g720_linux/probes/vk_probe_g720_v2.c` que envíe `4096` command buffers en un solo `vkQueueSubmit` y compruebe `vkWaitForFences == VK_SUCCESS`.
  - Correr FauxVkTest y confirmar `stress.many_command_buffers_one_submit : PASS`.

#### 1.2 Cazar y corregir `perf.fb_local_barrier_overdraw` (`SIGABRT`) y opcodes faltantes en Kraid
- **Problema confirmado:** En `v1.0.7-exp-kraid-full`, `perf.fb_local_barrier_overdraw` cerró con `exit_code: 134, signal: 6` (`SIGABRT`), mientras que en `v1.0.7-exp-frontier` **pasó limpio**. Además, en el juego `01006BB00C6F0000` saltó `Unsupported ALU instruction: fsin` (ya corregido en `e22e468`).
- **Pasos:**
  1. Con el teléfono conectado por ADB, limpiar logcat (`adb logcat -c`), lanzar el check `perf.fb_local_barrier_overdraw` con `RUST_BACKTRACE=1` (o capturar `adb logcat -d -b crash` + `grep -iE 'panvk|kraid|panic|assert|abort'`) para ver la línea exacta del `abort()`.
  2. Auditar `src/panfrost/compiler/kraid/nir.rs` (`match alu.op` y `match intrin.intrinsic`) contra `src/panfrost/compiler/bifrost/bifrost_compile.c` para asegurar que **ningún** opcode/intrinsic NIR emitido por `mali-panvk` (que en Mesa `main` tenía un pass extra como `pan_nir_lower_trig`) llegue sin manejar al `panic!("Unsupported ...")` de Kraid.
  3. Añadir test `exp.trig_sincos` (`sin(x)` y `cos(x)` en compute/fragment para varios ángulos en `[-10π, 10π]`) a `vk_probe_g720_v2` y validar precisión (`< 1e-3`) sobre `e22e468`.

---

### Fase 2 — Rendimiento Real en Juegos y Benchmarks (Kraid + Ancho de Banda)

#### 2.1 Optimización de *helper lanes* en bucles de Kraid (`compat.helper_loop_terminator`)
- **Diagnóstico confirmado:**
  - En el JSON de `v1.0.7-exp-kraid-full`, `compat.helper_loop_terminator` pasó por conformidad pero tardó **`678.94 ms`** (vs control `3.24 ms` y umbral óptimo `29.71 ms`).
  - En `src/panfrost/compiler/kraid/opt_flow.rs` línea `331`, el comentario confirma: `// is fine as that's only for loops and helpers can't be killed in loops`.
- **Acción:**
  1. Revisar si Mesa `main` upstream ya actualizó `kraid/opt_flow.rs` (hacer `git fetch` en `wt-kraid` y comparar `git log --oneline src/panfrost/compiler/kraid/`).
  2. Portar las mejoras upstream de `kraid/` (terminación de helpers, scheduling, register allocator, peepholes) hacia `mali-panvk`, preservando nuestros parches (`fsin`/`fcos`, `softfp64`, `USE_KRAID_ALL`).
  3. Medir antes y después en `compat.helper_loop_terminator`, `compute_nbody`, `pipeline_barriers` y `hdr_2160p` (siempre con el teléfono **frío** para evitar ruido de DVFS).

#### 2.2 Auditoría de Compresión AFBC y Ancho de Banda en `PAN_ARCH=12` (Mali-G720)
- **Contexto real:** En carrera de Mario Kart 8 Deluxe (Peanuts, `66 render passes`, `0.75x`), el cuello real es GPU (`p50 = 16.9 ms`, `thermal 0`, sin throttling). En `hdr_2160p` el cuello también es ancho de banda/fillrate.
- **Archivos a auditar:**
  - `src/panfrost/vulkan/panvk_image.c` (líneas `110–240`, selección de modificadores AFBC para imágenes internas color y depth/stencil).
  - `src/panfrost/vulkan/panvk_physical_device.c` (líneas `1629–1790`, condiciones donde se descarta AFBC).
  - `src/panfrost/vulkan/panvk_vX_cmd_draw.c` (líneas `105–120`, resolve/AFBC en tiles).
- **Acción:**
  1. Instrumentar (con un log temporal bajo variable `PANVK_DEBUG` o contador) cuántas imágenes `COLOR_ATTACHMENT` / `DEPTH_STENCIL_ATTACHMENT` internas están obteniendo AFBC vs `U_INTERLEAVED` en `vk_probe_g720` y en juegos.
  2. Revisar si `VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT` o flags de uso innecesarios (como `STORAGE` implícito en emuladores) están deshabilitando AFBC cuando `PAN_ARCH >= 10` sí soporta AFBC mutable/view-compatible.
  3. Evaluar **AFRC** (*Arm Framebuffer Compression*) si Mesa `main` (`wt-kraid`) ya trae soporte en `pan_mod_afrc` para `PAN_ARCH=12`.
  4. **Criterio:** Cualquier cambio en AFBC debe pasar `25/25` + `7/7` + `101/101` FauxVkTest sin artefactos y medirse en `hdr_2160p` y `subpasses` en frío.

---

### Fase 3 — Features de "Gran Nivel" para Compatibilidad AAA / DX11 / DX12

#### 3.1 `depthBounds` condicional (`~100–150 LOC`)
- **Por qué importa:** Motores modernos (UE4/UE5, idTech, traductores DX11/DX12) utilizan *Depth Bounds Test* para iluminación diferida y sombras; hoy reporta `depthBounds = false`.
- **Archivos a modificar:**
  - `src/panfrost/vulkan/panvk_vX_physical_device.c`: habilitar `.depthBounds = PAN_ARCH >= 9`.
  - `src/panfrost/vulkan/csf/panvk_vX_cmd_draw.c` (alrededor de líneas `2630–2665`): leer `dyns->ds.depth.bounds_test.enable`, `min`, `max` (`vkCmdSetDepthBounds` / `vkCmdSetDepthBoundsTestEnable` ya existen en `vk_dynamic_graphics_state`).
  - `src/panfrost/vulkan/panvk_vX_shader.c` / NIR pass: inyectar la comparación `z < min || z > max -> discard` (leyendo depth del tile buffer vía `load_tile` / `SYSVAL` de bounds) y forzar `MALI_PIXEL_KILL_FORCE_LATE` **estrictamente solo cuando `bounds_test.enable == true`**.
- **Regla anti-regresión:** Cuando `depthBoundsTestEnable == false`, el pipeline debe generar **exactamente** el mismo descriptor/shader con Early-ZS/FPK intacto (cero impacto en FPS normales).
- **Verificación:** Nuevo test `exp.depth_bounds` en `vk_probe_g720_v2` (dibuja a `z=0.2`, `z=0.5`, `z=0.8` con bounds `[0.4, 0.6]` → solo `z=0.5` visible; verifica además cambio dinámico con `vkCmdSetDepthBounds`).

#### 3.2 Proyecto Estrella `v1.1.0` — Prototipo `sparseBinding` + `sparseResidency` vía `KBASE_IOCTL_MEM_ALIAS`
- **Realidad técnica ya investigada en el código:**
  - En `src/panfrost/vulkan/panvk_vX_physical_device.c` (línea `331`): `bool has_sparse = PAN_ARCH >= 10 && !kbase;` está apagado únicamente porque `kbase_kmod_vm_bind` (`src/panfrost/lib/kmod/kbase_kmod.c:1045–1072`) rechaza `ops[i].va.start != PAN_KMOD_VM_MAP_AUTO_VA`.
  - **Ventaja clave ya presente en `kbase_kmod.c` (líneas `2105–2175`):** `KBASE_IOCTL_MEM_ALIAS` (`_IOWR(KBASE_IOCTL_TYPE, 21, union kbase_ioctl_mem_alias)`) **ya está definido y funcionando en `/dev/mali0`**. Permite construir una región GPU VA contigua a partir de una lista de `struct kbase_mem_aliasing_info { handle, offset, length }` (en páginas de 4 KiB).
- **Plan incremental (sin romper `Frontier`/`Kraid`):**
  1. **Paso 3.2.1 — Micro-probe en `/dev/mali0` (antes de tocar PanVK):**
     Escribir un pequeño test en `/home/dcortez/panvk_g720_linux/probes/kbase_sparse_probe.c` que pruebe directo contra `/dev/mali0`:
     - Límite máximo de `nents` en `KBASE_IOCTL_MEM_ALIAS` en `mali_kbase_mt6899_r49`.
     - Si `MEM_ALIAS` acepta mezclar slices de distintos BOs (`bo_A`, `bo_B`, y un `zero_page_bo` de 64 KiB repetido para tiles no residentes) con `BASE_MEM_COHERENT_LOCAL`.
     - Si `MEM_ALIAS` permite `handle = 0` o requiere un `zero_page_bo` real (leído como ceros y descartando escrituras o mapeado solo lectura).
  2. **Paso 3.2.2 — Diseño del backend `kbase_sparse` (solo si el Paso 3.2.1 confirma soporte del kernel):**
     - **Etapa A (`sparseBinding` + `sparseResidencyBuffer`):** Implementar una tabla de páginas/bloques de `64 KiB` por recurso sparse en `kbase_kmod.c` + `panvk_bind_queue.c`. En `vkQueueBindSparse`, reconstruir el alias `MEM_ALIAS` (nota crítica: el `gpu_va` nuevo debe propagarse si el recurso ya tenía VA asignado, o bien usar una indirección/actualización controlada antes de emitir trabajos que referencien ese recurso).
     - **Etapa B (`sparseResidencyImage2D`):** Si Etapa A es sólida, extender al bloque estándar 2D de `64 KiB` en imágenes `U_INTERLEAVED`.
  3. **Verificación estricta:** Crear `exp.sparse_buffer_bind` y `exp.sparse_image2d` en `vk_probe_g720_v2`; pasar sin `GPU_PAGE_FAULT`, sin fugas de memoria y con `0` fallos en los 25+7 tests existentes.

---

## 4. Líneas Rojas y Trampas Ya Investigadas (NO perder tiempo aquí)

> [!CAUTION]
> Estas dos áreas ya fueron auditadas en código real y deben evitarse salvo cambio de arquitectura mayor:

1. **`VK_KHR_present_wait` (`wsi.present_wait` en FauxVkTest):**
   - **Trampa descubierta:** En Android, el loader del sistema (`libvulkan.so` / AOSP `swapchain.cpp`) implementa `VK_KHR_swapchain` y `vkQueuePresentKHR` y solo llama al ICD a través de `VK_ANDROID_native_buffer` (`panvk_AcquireImageANDROID` / `QueueSignalReleaseImageANDROID`).
   - Quitar `#ifdef PANVK_USE_WSI_PLATFORM` en `panvk_vX_physical_device.c:130–139` **NO** hará funcionar `VK_KHR_present_wait` porque el ICD ni siquiera recibe `vkQueuePresentKHR`. Implementarlo requeriría reemplazar el stack de swapchain Android completo (no compensa el riesgo por 1 check sin impacto en juegos).
2. **`VK_EXT_fragment_shader_interlock`:**
   - **Prohibido simular con spinlocks globales** (riesgo alto de deadlock de warps / GPU TDR en `mali_kbase`). Mali-G720 ya ofrece **`VK_EXT_rasterization_order_attachment_access`** + **`VK_EXT_shader_tile_image`** por hardware TBDR.

---

## 5. Preparación para Publicación en GitHub (Con Créditos)

Cuando `v1.1.0-frontier` y `v1.1.0-kraid` pasen todas las suites (`25/25`, `v2`, FauxVkTest):
1. **Higiene del repositorio:** Verificar con `git status` y `git log` que **ningún binario propietario** del teléfono (`libGLES_mali.so`, `mapper.mediatek.so`, dumps `vendor_stock`) esté trackeado en git.
2. **`README.md` y `NOTICE.txt` con créditos claros:**
   - **Mesa 3D / Panfrost & PanVK upstream** (Collabora, Arm y autores de Kraid Rust).
   - **`JimVulkan/mali-panvk`** (base `kbase_kmod`, emulación `BC1–BC7` y soporte Android/gralloc).
   - Documentar los parches `v1.0.7` → `v1.1.0` probados en hardware real (**POCO X7 Pro / Dimensity 8400-Ultra / Mali-G720 MC7**).
3. **GitHub Releases:** Publicar los ZIPs normales (`PanVK-G720-mt6899-v1.1.0-frontier.zip` y `PanVK-G720-mt6899-v1.1.0-kraid.zip`) junto con sus `SHA256` y la tabla de resultados verificados en FauxVkDB.

---

## 6. Prompt Listo para Copiar en la Próxima Sesión

```text
Vamos a trabajar en PanVK Mali-G720 MC7 v1.1.0.
Primero lee completo /home/dcortez/panvk_g720_linux/PLAN_MAESTRO_PANVK_G720_V1_1_0.md (en WSL Gentoo).
Mi teléfono POCO X7 Pro está conectado por ADB Wi-Fi en 192.168.1.23:<PON_AQUI_TU_PUERTO>.
Empecemos por la Fase 1 (1.1 fix del ring de 4096 command buffers en kbase_kmod.c, 1.2 cazar el SIGABRT de perf.fb_local_barrier_overdraw en Kraid-Full y 1.3 verificar fsin/fcos).
Recuerda: compilar con -j4 (C) / -j2 (Rust) y generar SOLO el ZIP normal único en Downloads (sin duplicados -adrenotools/-gamehub).
```
