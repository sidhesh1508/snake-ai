#!/usr/bin/env python3
"""Stop hook: if Claude changed files this turn, its reply after the last
change must contain the COMMIT ADVICE block that CLAUDE.md requires.

Exit 2 sends Claude back to add it. When the stop was already caused by a
hook (stop_hook_active), it lets Claude stop, so it can never loop.
"""
import json
import sys

FILE_TOOLS = {"Edit", "Write", "MultiEdit", "NotebookEdit"}
MARKER = "COMMIT ADVICE:"


def is_real_prompt(entry):
    if entry.get("type") != "user":
        return False
    content = entry.get("message", {}).get("content")
    if isinstance(content, str):
        return True
    if isinstance(content, list):
        kinds = {c.get("type") for c in content if isinstance(c, dict)}
        return "tool_result" not in kinds and bool(kinds)
    return False


def main():
    try:
        data = json.load(sys.stdin)
    except Exception:
        sys.exit(0)
    if data.get("stop_hook_active"):
        sys.exit(0)
    path = data.get("transcript_path")
    if not path:
        sys.exit(0)
    try:
        with open(path, encoding="utf-8") as f:
            entries = [json.loads(line) for line in f if line.strip()]
    except Exception:
        sys.exit(0)

    start = 0
    for i, e in enumerate(entries):
        if is_real_prompt(e):
            start = i
    turn = entries[start + 1:]

    changed = False
    text_after_change = []
    for e in turn:
        if e.get("type") != "assistant":
            continue
        content = e.get("message", {}).get("content", [])
        if not isinstance(content, list):
            continue
        for c in content:
            if not isinstance(c, dict):
                continue
            if c.get("type") == "tool_use" and c.get("name") in FILE_TOOLS:
                changed = True
                text_after_change = []
            elif c.get("type") == "text":
                text_after_change.append(c.get("text", ""))

    last = data.get("last_assistant_message")
    if isinstance(last, str):
        text_after_change.append(last)

    if changed and MARKER not in "\n".join(text_after_change):
        print("Files changed this turn but the reply has no COMMIT ADVICE block. "
              "Add it as CLAUDE.md describes (COMMIT or DO NOT COMMIT, Reason, "
              "and Message only for COMMIT).", file=sys.stderr)
        sys.exit(2)
    sys.exit(0)


if __name__ == "__main__":
    main()
