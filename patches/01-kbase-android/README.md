# 01-kbase-android

Android `mali_kbase` r49 backend, `/dev/mali0` enumeration, Android WSI/gralloc, 16 KiB ELF alignment, and shader cache path.

- `0001-panvk-guard-nonexistent-render-node-47685.patch`: Avoid calling `open()` when `drm_device` has no `DRM_NODE_RENDER` bit set while preserving the `drm_device == NULL` (`PANVK_KBASE_PATH`) kbase path.
