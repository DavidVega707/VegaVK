#!/usr/bin/env python3
"""
Compare FauxVkTest JSON reports across PanVK / System drivers for Mali-G720 MC7.
Works identically on Windows and Linux (Python 3.8+, stdlib only).

Usage:
    python3 scripts/compare_reports.py reports/raw_json/
"""
from __future__ import annotations

import json
import sys
from pathlib import Path


def summarize_report(path: Path) -> dict:
    data = json.loads(path.read_text(encoding="utf-8"))
    drv = data.get("driver", {})
    sel = drv.get("selection") or path.stem

    feat_counts = {"pass": 0, "fail": 0, "unsupported": 0, "untested": 0}
    feat_fails: list[str] = []
    untested_bits: list[str] = []
    bit_verdicts: dict[str, str] = {}

    for feat_name, feat_obj in (data.get("features") or {}).items():
        bits = feat_obj.get("bits") or {}
        for bit_name, bit_obj in bits.items():
            verdict = bit_obj.get("verdict", "unknown")
            key = f"{feat_name}.{bit_name}"
            bit_verdicts[key] = verdict
            if verdict in feat_counts:
                feat_counts[verdict] += 1
            if verdict == "fail":
                feat_fails.append(key)
            elif verdict == "untested":
                untested_bits.append(key)

    core_counts = {"pass": 0, "fail": 0, "unsupported": 0, "untested": 0}
    core_fails: list[str] = []
    core_verdicts: dict[str, str] = {}
    for item in data.get("core") or []:
        cid = item.get("id", "unknown")
        verdict = item.get("verdict", "unknown")
        core_verdicts[cid] = verdict
        if verdict in core_counts:
            core_counts[verdict] += 1
        if verdict == "fail":
            core_fails.append(cid)

    exts = set()
    for e in data.get("extensions") or []:
        exts.add(e if isinstance(e, str) else e.get("name") or e.get("extensionName", ""))
    exts.discard("")

    return {
        "file": path.name,
        "selection": sel,
        "info": drv.get("info", ""),
        "api": drv.get("api_version", ""),
        "generated_utc": data.get("generated_utc", ""),
        "extensions": exts,
        "feat_counts": feat_counts,
        "core_counts": core_counts,
        "total_pass": feat_counts["pass"] + core_counts["pass"],
        "total_fail": feat_counts["fail"] + core_counts["fail"],
        "total_unsup": feat_counts["unsupported"] + core_counts["unsupported"],
        "total_untested": feat_counts["untested"] + core_counts["untested"],
        "feat_fails": sorted(feat_fails),
        "core_fails": sorted(core_fails),
        "untested_bits": sorted(untested_bits),
        "bit_verdicts": bit_verdicts,
        "core_verdicts": core_verdicts,
    }


def main() -> int:
    target = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parent.parent / "reports" / "raw_json"
    files = sorted(target.glob("*.json"))
    if not files:
        print(f"No JSON reports found in {target}", file=sys.stderr)
        return 1

    # Deduplicate by driver selection keeping newest generated_utc
    by_sel: dict[str, dict] = {}
    for f in files:
        s = summarize_report(f)
        prev = by_sel.get(s["selection"])
        if prev is None or s["generated_utc"] >= prev["generated_utc"]:
            by_sel[s["selection"]] = s

    rows = sorted(by_sel.values(), key=lambda r: (-r["total_pass"], r["total_fail"], -len(r["extensions"])))

    lines: list[str] = []
    lines.append("# Comparativa Automática de Reportes Vulkan (Mali-G720 MC7)")
    lines.append("")
    lines.append("| Driver | API | Exts | **Total PASS** | **Total FAIL** | Unsup | Untested | BC | nullDescriptor | vp_index |")
    lines.append("| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |")
    for r in rows:
        bc = r["bit_verdicts"].get("VkPhysicalDeviceFeatures.textureCompressionBC", "-")
        nd = r["bit_verdicts"].get("VK_EXT_robustness2.nullDescriptor", "-")
        vp = r["core_verdicts"].get("stress.vp_index_draw_memory", "-")
        lines.append(
            f"| `{r['selection']}` | `{r['api']}` | {len(r['extensions'])} | **{r['total_pass']}** | **{r['total_fail']}** | "
            f"{r['total_unsup']} | {r['total_untested']} | `{bc}` | `{nd}` | `{vp}` |"
        )

    lines.append("")
    lines.append("## Detalle de Fallos por Driver")
    for r in rows:
        all_fails = r["feat_fails"] + r["core_fails"]
        lines.append(f"- **`{r['selection']}`** (`{r['info']}`): {len(all_fails)} fail(s)")
        if all_fails:
            lines.append(f"  - {', '.join(f'`{x}`' for x in all_fails)}")

    # Highlight union of passes across all tested drivers (achievable ceiling on hardware)
    all_checks_passed: set[str] = set()
    for r in rows:
        for k, v in r["bit_verdicts"].items():
            if v == "pass":
                all_checks_passed.add(f"feat:{k}")
        for k, v in r["core_verdicts"].items():
            if v == "pass":
                all_checks_passed.add(f"core:{k}")
    lines.append("")
    lines.append(f"## Techo Comprobado en Hardware (Unión de PASS entre todos los builds): **{len(all_checks_passed)} checks**")

    if "panvk_faux123_v1.1.9" in by_sel:
        base = by_sel["panvk_faux123_v1.1.9"]
        lines.append("")
        lines.append("## Checks que otros drivers PASAN y `panvk_faux123_v1.1.9` NO:")
        for r in rows:
            if r["selection"] == "panvk_faux123_v1.1.9":
                continue
            gains = []
            for k, v in r["bit_verdicts"].items():
                if v == "pass" and base["bit_verdicts"].get(k) != "pass":
                    gains.append(f"{k} (faux={base['bit_verdicts'].get(k)})")
            for k, v in r["core_verdicts"].items():
                if v == "pass" and base["core_verdicts"].get(k) != "pass":
                    gains.append(f"{k} (faux={base['core_verdicts'].get(k)})")
            if gains:
                lines.append(f"- **`{r['selection']}`** gana {len(gains)}: " + ", ".join(f"`{g}`" for g in gains))

    output_md = "\n".join(lines) + "\n"
    out_path = target.parent / "comparison_matrix.md"
    out_path.write_text(output_md, encoding="utf-8")
    print(output_md)
    print(f"[OK] Saved matrix to: {out_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
