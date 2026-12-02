#!/usr/bin/env python3
"""Package stripped libvulkan_panfrost.so into both Adrenotools and GameHub zips."""
import json
import os
import subprocess
import sys
import zipfile


def main():
    if len(sys.argv) < 3:
        print(f"Usage: {sys.argv[0]} <stripped_libvulkan_panfrost.so> <version_tag> [out_dir]", file=sys.stderr)
        return 1

    lib_path = sys.argv[1]
    ver = sys.argv[2]
    out_dir = sys.argv[3] if len(sys.argv) > 3 else "dist"
    os.makedirs(out_dir, exist_ok=True)

    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    notice_path = os.path.join(root, "src", "mali-panvk", "android", "NOTICE.txt")
    commit = subprocess.run(
        ["git", "-C", os.path.join(root, "src", "mali-panvk"), "rev-parse", "--short", "HEAD"],
        capture_output=True, text=True, check=False
    ).stdout.strip() or "custom"

    normal_only = "--normal" in sys.argv
    if normal_only:
        targets = [
            ("", "libvulkan_panfrost.so", f"PanVK G720 mt6899 {ver} ({commit})"),
        ]
    else:
        targets = [
            ("adrenotools", "libvulkan_panfrost.so", f"PanVK G720 mt6899 {ver} ({commit})"),
            ("gamehub", "libvulkan_freedreno.so", f"PanVK G720 mt6899 {ver} ({commit}) [GameHub]"),
        ]

    for flavor, lib_name, disp_name in targets:
        meta = {
            "schemaVersion": 1,
            "name": disp_name,
            "description": f"Custom PanVK Mesa 27.0 for Mali-G720 MC7 (mt6899 / mali_kbase r49) [{ver}].",
            "author": "PanVK-G720-Custom",
            "packageVersion": ver,
            "vendor": "Mesa",
            "driverVersion": "Vulkan 1.4.363",
            "minApi": 31,
            "libraryName": lib_name,
        }
        suffix = f"-{flavor}" if flavor else ""
        zip_path = os.path.join(out_dir, f"PanVK-G720-mt6899-{ver}{suffix}.zip")
        with zipfile.ZipFile(zip_path, "w", zipfile.ZIP_DEFLATED) as z:
            z.writestr("meta.json", json.dumps(meta, indent=2) + "\n")
            z.write(lib_path, lib_name)
            if os.path.exists(notice_path):
                z.write(notice_path, "NOTICE.txt")
        print(f"[OK] Packaged {zip_path} ({os.path.getsize(zip_path) / 1e6:.2f} MB)")

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
