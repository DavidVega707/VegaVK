# 03-vulkan-features-compat

Vulkan extension support, hardware FPK guards, format export paths, and application compatibility fixes.

- `0001-panvk-blend-fpk-any-dest-read-0028.patch`: Set `blend_info->any_dest_read = true` when `color_write_enables == 0`, `write_mask == 0`, or `PIPE_LOGICOP_NOOP` skips a color attachment write, protecting hardware FPK.
