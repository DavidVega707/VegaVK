# VegaVK 1.2.6 para POCO X7 Pro

Controlador Vulkan basado en Mesa PanVK para emulación en Android. Esta versión se ha probado en un **POCO X7 Pro con Mali-G720 MC7, MT6899, Android 17 y kbase**.

**Empieza con RC1.** Si quieres probar un juego que usa recursos de memoria dispersa, compara la misma escena con Experimental Sparse.

## Descargas

En [GitHub Releases](https://github.com/DavidVega707/VegaVK/releases), abre la versión 1.2.6 y busca el ZIP correspondiente en **Assets**.

| Variante | Archivo | Uso recomendado |
|---|---|---|
| RC1 | `VegaVK-G720-mt6899-v1.2.6-rc1.zip` | Primera opción para jugar y evaluar estabilidad |
| Experimental Sparse | `VegaVK-G720-mt6899-v1.2.6-exp-sparse.zip` | Pruebas de residencia dispersa en búferes e imágenes 2D |

Los dos paquetes son ARM64 y requieren como mínimo Android 12 (API 31). La validación se limita al dispositivo y sistema indicados arriba, con páginas de 4 KiB. Las bibliotecas tienen segmentos ELF alineados a 16 KiB. Falta verificar su carga en sistemas con páginas de ese tamaño.

## Instalación en Eden

1. Cierra el juego y anota qué controlador usas actualmente.
2. Abre el gestor de controladores de GPU de Eden. Instala el ZIP **sin descomprimirlo**.
3. Selecciona VegaVK 1.2.6 y reinicia Eden. Si el juego tiene ajustes propios, comprueba también qué controlador está seleccionado allí.
4. Si aparecen errores gráficos, bloqueos o cierres, vuelve a elegir el controlador anterior o el del sistema y reinicia Eden.

## Cambios técnicos

Ambas variantes incorporan correcciones en la sincronización de colas CSF y la actualización de estado tras dibujos indirectos. La especialización de shaders de vértices IDVS recorre todas las ramas del programa en arquitecturas v12 y posteriores.

Para investigar la corrupción gráfica en *Breath of the Wild*, el controlador evita guardar dos veces el mismo destino de color cuando identifica dos vistas RGBA8 compatibles y un único escritor. En pases ambiguos conserva el comportamiento original. Falta verificar el alcance de esta corrección en partidas prolongadas.

| Ajuste en el POCO X7 Pro | RC1 | Experimental Sparse |
|---|---|---|
| `PANVK_BIND_SKIP` | 1 | 1 |
| `PANVK_LAZY_INVAL` | 0 | 1 |
| Optimización de esperas `WAIT_ANY` | Desactivada | Activada |
| Sparse Residency | Desactivada | Condicionada a una prueba de `MEM_ALIAS` |

### Límites de la experimental

La prueba de arranque comprueba si kbase puede conservar la dirección virtual al reasignar memoria. Si falla, el controlador desactiva las funciones dispersas. Si la dirección cambia durante el juego y no se recupera, puede producirse `VK_ERROR_DEVICE_LOST`. Guarda la partida antes de probar.

- Bloques de 64 KiB y máximo de 1 GiB por recurso disperso.
- Sin residencia dispersa para imágenes 3D o multisample. Las lecturas de bloques sin asignar no garantizan ceros.
- La reasignación puede causar pausas mientras se vacían las colas de GPU.

## Validación

Pruebas directas con `vk_probe_g720_v2` por ADB, con la caché de shaders desactivada. Cada ronda repite los mismos casos.

| Variante | Rondas completas | Casos superados | Omitidos | Fallos en rondas completas |
|---|---:|---:|---:|---:|
| RC1 | 30 de 30 | 360 | 60 | 0 |
| Experimental Sparse | 30 de 30 | 420 | 0 | 0 |

RC1 omite las dos pruebas dispersas por ronda. La experimental superó las comprobaciones de datos en búferes e imágenes 2D. La serie experimental se completó en dos sesiones con el mismo binario, 12 rondas iniciales y 18 adicionales por ADB inalámbrico.

Estos resultados corresponden a pruebas Vulkan aisladas. Quedan pendientes las comparaciones de FPS, temperatura y estabilidad en sesiones largas con emuladores. PanVK en esta compilación carece de certificación de conformidad Vulkan.

## Compatibilidad con Eden

Se han reportado sombras desplazadas y nubes ausentes. Falta confirmar la variante y reproducir la escena. Si te ocurre, incluye una captura y la configuración gráfica del emulador.

## Cómo informar de un problema

Abre un [issue](https://github.com/DavidVega707/VegaVK/issues) con el modelo de teléfono, versión de Android, variante del driver, emulador y versión, juego, resolución, escena y pasos para reproducir el fallo. Indica si ocurre también con el controlador anterior. Si adjuntas registros, elimina los datos personales.

## Base y créditos

Basado en [DavidVega707/mali-panvk, revisión eb0b689a](https://github.com/DavidVega707/mali-panvk/tree/eb0b689a118a06b06a12eba2a242907183c10d9a), con aportes de [Mesa](https://mesa3d.org/), [JimVulkan](https://github.com/JimVulkan/mali-panvk) y [bmdhacks](https://github.com/bmdhacks/armsx2-turnip). Cada ZIP incluye los avisos y licencias de terceros en `NOTICE.txt`.

## Código y resultados

| Variante | Código | Registro de pruebas |
|---|---|---|
| RC1 | [v1.2.6-rc1](https://github.com/DavidVega707/mali-panvk/tree/v1.2.6-rc1) | [30 rondas](rc1.txt) |
| Experimental Sparse | [v1.2.6-exp-sparse](https://github.com/DavidVega707/mali-panvk/tree/v1.2.6-exp-sparse) | [30 rondas](exp-sparse.txt) |

Los [parches](../../patches/v1.2.6) se aplican sobre eb0b689a en orden numérico. RC1 utiliza el primero y Experimental Sparse los tres. El identificador interno de Mesa de la experimental corresponde al segundo parche porque el tercero se registró en Git después de compilar. Verifica los ZIP con [SHA256SUMS.txt](SHA256SUMS.txt).
