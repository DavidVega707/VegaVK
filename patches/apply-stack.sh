#!/usr/bin/env bash
set -euo pipefail

if [ "$#" -lt 1 ]; then
  echo "Usage: $0 <mesa-src-dir> [include_experimental=0|1]" >&2
  exit 1
fi

MESA_DIR="$1"
INCLUDE_EXP="${2:-0}"
PATCH_ROOT="$(cd "$(dirname "$0")" && pwd)"

LAYERS=(
  "01-kbase-android"
  "02-csf-sync-memory"
  "03-vulkan-features-compat"
  "04-compiler-c-valhall"
  "05-compiler-kraid-rust"
)

if [ "$INCLUDE_EXP" = "1" ]; then
  LAYERS+=("06-optional-experimental")
fi

for layer in "${LAYERS[@]}"; do
  dir="$PATCH_ROOT/$layer"
  [ -d "$dir" ] || continue
  shopt -s nullglob
  patches=("$dir"/*.patch)
  shopt -u nullglob
  for p in "${patches[@]}"; do
    echo "[apply-stack] $layer/$(basename "$p")"
    git -C "$MESA_DIR" apply --check "$p"
    git -C "$MESA_DIR" apply "$p"
  done
done

echo "[apply-stack] Done."
