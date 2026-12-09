#!/usr/bin/env python3
"""Compare a raw upstream Angband/variant src/ tree against an OmnibandTk variant src/ tree."""

from __future__ import annotations

import argparse
import difflib
import json
import re
from pathlib import Path

SYM_RE = re.compile(
    r"\b(angtk_\w+|Bind_\w+|QE_\w+|Sound_\w+|Widget_\w+|Icon_\w+|"
    r"TNB\w*|PLATFORM_\w+|ZANGBANDTK|ANGBANDTK|KANGBANDTK|OANGBANDTK|"
    r"Prompt_\w+|dbwin|g_interp|Term_\w+|p_ptr->\w+)\b"
)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("upstream_src", help="Path to raw upstream src/ directory")
    parser.add_argument("variant_src", help="Path to OmnibandTk variant src/ directory")
    parser.add_argument("--json-out", help="Optional JSON output path")
    args = parser.parse_args()

    ref = Path(args.upstream_src)
    tk = Path(args.variant_src)

    ref_files = {p.name: p for p in ref.glob("*") if p.is_file() and p.suffix in {".c", ".h"}}
    tk_files = {p.name: p for p in tk.glob("*") if p.is_file() and p.suffix in {".c", ".h"}}

    only_tk = sorted(tk_files.keys() - ref_files.keys())
    only_ref = sorted(ref_files.keys() - tk_files.keys())
    common = sorted(tk_files.keys() & ref_files.keys())

    unchanged: list[str] = []
    modified: list[dict] = []

    for name in common:
        rl = ref_files[name].read_text(encoding="latin-1").splitlines()
        tl = tk_files[name].read_text(encoding="latin-1").splitlines()
        if rl == tl:
            unchanged.append(name)
            continue
        diff = list(difflib.unified_diff(rl, tl, n=0))
        added = [l[1:] for l in diff if l.startswith("+") and not l.startswith("+++")]
        removed = [l[1:] for l in diff if l.startswith("-") and not l.startswith("---")]
        syms = sorted({m.group(1) for l in added for m in SYM_RE.finditer(l)})
        tnb_blocks = sum(1 for l in added if "TNB" in l or "PLATFORM_" in l)
        modified.append(
            {
                "file": name,
                "added": len(added),
                "removed": len(removed),
                "tnb_markers": tnb_blocks,
                "symbols": syms[:15],
            }
        )

    modified.sort(key=lambda x: -(x["added"] + x["removed"]))

    print(f"Only in Tk variant ({len(only_tk)}): {', '.join(only_tk)}")
    print(f"Only in upstream ({len(only_ref)}): {', '.join(only_ref)}")
    print(f"Unchanged ({len(unchanged)}): {', '.join(unchanged)}")
    print(f"\nModified ({len(modified)} files, sorted by churn):")
    for m in modified:
        syms_str = ", ".join(m["symbols"][:6])
        print(f"  {m['file']:16s} +{m['added']:4d} / -{m['removed']:4d}  (TNB:{m['tnb_markers']:3d})  {syms_str}")

    if args.json_out:
        out = Path(args.json_out)
        out.parent.mkdir(parents=True, exist_ok=True)
        out.write_text(
            json.dumps(
                {
                    "only_tk": only_tk,
                    "only_ref": only_ref,
                    "unchanged": unchanged,
                    "modified": modified,
                },
                indent=2,
            ),
            encoding="utf-8",
        )
        print(f"\nWrote diff summary to {out}")


if __name__ == "__main__":
    main()
