# 02-csf-sync-memory

CSF queue/sync fast-paths, ACE-Lite coherent pools, `PANVK_TLS_SPARSE`, RAM-scaled heap, per-layer CRC invalidation, and per-arch geometry buffer sizing.

- `0001-panvk-csf-v14-geom-buf-128kib-0087.patch`: Raise `geom_buf` allocation, `root_cs` capacity, and tiler descriptor size encoding to `128 KiB` when `PAN_ARCH >= 14`.
