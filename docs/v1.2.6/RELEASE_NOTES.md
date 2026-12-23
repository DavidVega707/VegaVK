# VegaVK 1.2.6 · RC1 y Experimental Sparse para POCO X7 Pro

**Versión preliminar para Mali-G720 MC7 (MT6899).** Recomendamos empezar con **RC1**. La segunda variante permite probar Sparse Residency en búferes e imágenes 2D cuando el kernel supera la comprobación inicial de memoria.

## Novedades

- Correcciones de sincronización de las colas CSF y del estado gráfico después de dibujos indirectos.
- Mejoras en la especialización de shaders de vértices IDVS para Mali v12 y posteriores.
- Mitigación para destinos de color duplicados, orientada a los errores gráficos observados en *Breath of the Wild*.
- Bibliotecas ARM64 con alineación ELF de 16 KiB, probadas en Android 17 con páginas de 4 KiB.

## Qué ZIP instalar

| Archivo en Assets | Resultado en el POCO X7 Pro |
|---|---|
| `VegaVK-G720-mt6899-v1.2.6-rc1.zip` | 30 de 30 rondas completas. 360 comprobaciones superadas. Las dos pruebas de memoria dispersa se omiten en cada ronda. |
| `VegaVK-G720-mt6899-v1.2.6-exp-sparse.zip` | 30 de 30 rondas completas. 420 comprobaciones superadas, incluidas las de memoria dispersa. Sin fallos en las 30 rondas. |

Las pruebas se ejecutaron con `vk_probe_g720_v2` directamente en el teléfono. El rendimiento en juegos y la estabilidad en sesiones largas siguen en evaluación.

> [!WARNING]
> Experimental Sparse puede provocar pausas o `VK_ERROR_DEVICE_LOST` si el kernel no conserva una dirección virtual. Guarda la partida antes de probar y conserva el controlador anterior.

En Eden, abre el gestor de controladores de GPU, instala el ZIP sin descomprimir, selecciónalo y reinicia el emulador. Para volver atrás, selecciona el controlador anterior o el del sistema.

## SHA-256

```text
fe9b002cafb080aca283eafdbbacb2446fea50bcb5403e5ea04b1dd3f1786141  VegaVK-G720-mt6899-v1.2.6-rc1.zip
72f47cc4771a76a4369fe0a887d4112d65a1f07739807555b48900e78ce48f42  VegaVK-G720-mt6899-v1.2.6-exp-sparse.zip
```

Basado en [Mesa PanVK para kbase](https://github.com/DavidVega707/mali-panvk/tree/eb0b689a118a06b06a12eba2a242907183c10d9a). Créditos y licencias en `NOTICE.txt` dentro de cada ZIP.
