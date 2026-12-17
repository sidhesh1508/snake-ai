#!/usr/bin/env python3
"""PostToolUse hook for Edit and Write.

Checks the edited file against the layout rules in CLAUDE.md:
- headers (.h/.hpp) only in include/, sources (.cpp) only in src/ or tests/
- nothing written inside vendor/
- core/ code and tests/ never include raylib
- src/main.cpp has no raylib include or raylib calls
Exit 2 shows the problems to Claude so it fixes them. It cannot undo the edit.
"""
import json
import os
import re
import sys

HEADER_EXT = {".h", ".hpp", ".hh"}
SOURCE_EXT = {".cpp", ".cc", ".cxx", ".c"}
RAYLIB_INCLUDE = re.compile(r'^\s*#\s*include\s*[<"](raylib|raymath|rlgl)\.h[>"]', re.M)
# A few common raylib calls, to catch main.cpp doing app work.
RAYLIB_CALL = re.compile(
    r"\b(InitWindow|CloseWindow|WindowShouldClose|BeginDrawing|EndDrawing|"
    r"ClearBackground|SetTargetFPS|IsKey(Pressed|Down|Released)|GetKeyPressed|"
    r"Draw[A-Z]\w*|GetFrameTime|GetTime)\s*\("
)


def main():
    try:
        data = json.load(sys.stdin)
    except Exception:
        sys.exit(0)
    path = data.get("tool_input", {}).get("file_path", "")
    root = os.environ.get("CLAUDE_PROJECT_DIR") or data.get("cwd") or os.getcwd()
    if not path:
        sys.exit(0)
    rel = os.path.relpath(os.path.abspath(path), os.path.abspath(root))
    if rel.startswith(".."):
        sys.exit(0)  # outside the project
    rel = rel.replace(os.sep, "/")
    parts = rel.split("/")
    ext = os.path.splitext(rel)[1].lower()
    problems = []

    if parts[0] == "vendor":
        problems.append(f"{rel}: vendor/ holds downloaded files and is never edited.")
    elif ext in HEADER_EXT and parts[0] != "include":
        problems.append(f"{rel}: headers belong in include/.")
    elif ext in SOURCE_EXT and parts[0] not in {"src", "tests"}:
        problems.append(f"{rel}: source files belong in src/ (tests in tests/).")

    text = ""
    if ext in HEADER_EXT | SOURCE_EXT and os.path.isfile(path):
        with open(path, encoding="utf-8", errors="replace") as f:
            text = f.read()

    in_core = len(parts) > 1 and parts[0] in {"include", "src"} and parts[1] == "core"
    if text and (in_core or parts[0] == "tests") and RAYLIB_INCLUDE.search(text):
        problems.append(f"{rel}: core/ and tests/ must not include raylib.")

    if rel == "src/main.cpp" and text:
        if RAYLIB_INCLUDE.search(text):
            problems.append("src/main.cpp: must not include raylib.")
        call = RAYLIB_CALL.search(text)
        if call:
            problems.append(f"src/main.cpp: raylib call '{call.group(1)}' found; "
                            "main only creates the application and runs it.")

    if problems:
        print("Layout check (CLAUDE.md):\n- " + "\n- ".join(problems), file=sys.stderr)
        sys.exit(2)
    sys.exit(0)


if __name__ == "__main__":
    main()
