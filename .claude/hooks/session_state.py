#!/usr/bin/env python3
"""SessionStart hook: give Claude the project state at the start of a session.

Prints docs/PROGRESS.md, a count of requirement statuses from
docs/REQUIREMENTS.md and short git status. Stdout becomes session context.
"""
import json
import os
import re
import subprocess
import sys


def main():
    try:
        data = json.load(sys.stdin)
    except Exception:
        data = {}
    root = os.environ.get("CLAUDE_PROJECT_DIR") or data.get("cwd") or os.getcwd()
    out = []

    progress = os.path.join(root, "docs", "PROGRESS.md")
    if os.path.isfile(progress):
        with open(progress, encoding="utf-8") as f:
            out.append("=== docs/PROGRESS.md ===\n" + f.read().strip())
    else:
        out.append("docs/PROGRESS.md is missing.")

    reqs = os.path.join(root, "docs", "REQUIREMENTS.md")
    if os.path.isfile(reqs):
        with open(reqs, encoding="utf-8") as f:
            rows = [l for l in f if re.match(r"^\|\s*[A-Z]+-\d+\s*\|", l)]
        counts = {}
        for row in rows:
            cells = [c.strip() for c in row.strip().strip("|").split("|")]
            status = cells[2] if len(cells) > 2 else "?"
            counts[status] = counts.get(status, 0) + 1
        summary = ", ".join(f"{k}: {v}" for k, v in sorted(counts.items()))
        out.append(f"=== Requirements ({len(rows)}) === {summary}")

    try:
        r = subprocess.run(["git", "status", "--short", "--branch"], cwd=root,
                           capture_output=True, text=True, timeout=10)
        if r.returncode == 0:
            out.append("=== git status ===\n" + (r.stdout.strip() or "clean"))
    except Exception:
        pass

    print("\n\n".join(out))
    sys.exit(0)


if __name__ == "__main__":
    main()
