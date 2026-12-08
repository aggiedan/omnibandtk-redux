#!/usr/bin/env python3
"""Scan OmnibandTk Redux Tcl scripts for Tcl/Tk 8.5 -> 8.6.18 migration items.

Outputs a compact JSON/Markdown report of flagged hunks (with context lines)
sized specifically for fast batch handoff to a local LLM (e.g., local-coder MCP).
"""

from __future__ import annotations

import argparse
import json
import re
from pathlib import Path

EXCLUDE_DIRS = {"deps", "build-out", "install-out", ".git"}

RULES: list[tuple[str, str, re.Pattern[str]]] = [
    (
        "version_check",
        "Version comparison or hardcoded 8.5/patchlevel check (prefer `package vsatisfies` / `package vcompare`)",
        re.compile(r"\b(?:8\.5(?:\.\d+)?|info\s+tclversion|info\s+patchlevel|tcl_version|tk_version|tk_patchLevel)\b"),
    ),
    (
        "private_tk_api",
        "Private `::tk::` / `tk::Priv` / legacy `tk...` internal Tk call (verify still exists in Tk 8.6.18)",
        re.compile(r"(?:::)?tk::Priv\b|::tk::[A-Z]\w*|\btk(?:ConsolePrompt|TabToWindow|CancelRepeat|ButtonInvoke|MenuFirstEntry)\b"),
    ),
    (
        "legacy_package",
        "External package that may be built-in or need rebuild in Tcl/Tk 8.6 (Img/PNG, TclZip/zlib, treectrl, Tkhtml, tile)",
        re.compile(r"\bpackage\s+require\s+(?:Img|TclZip|treectrl|Tkhtml|tile|dbwin)\b"),
    ),
    (
        "deprecated_86_90",
        "Deprecated/changed Tcl syntax or commands (`case`, `bgerror`, `catch` option handling, `::errorInfo`)",
        re.compile(r"^\s*(?:case\s+|proc\s+bgerror\b)"),
    ),
    (
        "tk_85_workaround",
        "Explicit Tk 8.5 bug workaround comment (check if fixed in Tk 8.6.18)",
        re.compile(r"#.*\b8\.5(?:\.\d+)?\b", re.IGNORECASE),
    ),
]


def scan_repo(root: Path, context: int = 4) -> list[dict]:
    findings: list[dict] = []
    for path in sorted(root.rglob("*.tcl")):
        if any(part in EXCLUDE_DIRS for part in path.parts):
            continue
        try:
            lines = path.read_text(encoding="utf-8", errors="replace").splitlines()
        except OSError:
            continue

        rel = path.relative_to(root).as_posix()
        file_hits: list[dict] = []
        for idx, line in enumerate(lines, start=1):
            for rule_id, desc, pattern in RULES:
                if pattern.search(line):
                    start = max(1, idx - context)
                    end = min(len(lines), idx + context)
                    snippet = "\n".join(
                        f"{n:4d}: {lines[n - 1]}" for n in range(start, end + 1)
                    )
                    file_hits.append(
                        {
                            "line": idx,
                            "rule": rule_id,
                            "description": desc,
                            "match": line.strip(),
                            "snippet": snippet,
                        }
                    )
                    break  # one rule per line to avoid duplicate noise

        if file_hits:
            findings.append(
                {
                    "file": rel,
                    "total_lines": len(lines),
                    "hit_count": len(file_hits),
                    "hits": file_hits,
                }
            )
    return findings


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", default=".", help="Repository root directory")
    parser.add_argument("--context", type=int, default=4, help="Context lines around each hit")
    parser.add_argument("--json-out", help="Optional path to write JSON handoff packet")
    args = parser.parse_args()

    root = Path(args.root).resolve()
    findings = scan_repo(root, context=args.context)

    total_hits = sum(f["hit_count"] for f in findings)
    print(f"Scanned Tcl scripts under {root}: {len(findings)} files flagged, {total_hits} total hits.\n")

    by_rule: dict[str, int] = {}
    for f in findings:
        for h in f["hits"]:
            by_rule[h["rule"]] = by_rule.get(h["rule"], 0) + 1

    print("Hits by category:")
    for rule_id, count in sorted(by_rule.items(), key=lambda kv: (-kv[1], kv[0])):
        print(f"  - {rule_id}: {count}")

    print("\nFiles flagged:")
    for f in findings:
        rules = sorted({h["rule"] for h in f["hits"]})
        print(f"  - {f['file']} ({f['hit_count']} hits: {', '.join(rules)})")

    if args.json_out:
        out_path = Path(args.json_out)
        out_path.parent.mkdir(parents=True, exist_ok=True)
        out_path.write_text(json.dumps(findings, indent=2), encoding="utf-8")
        print(f"\nWrote local-LLM handoff packet to {out_path}")


if __name__ == "__main__":
    main()
