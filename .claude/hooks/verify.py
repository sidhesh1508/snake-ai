#!/usr/bin/env python3
"""Stop hook: build Debug and run SnakeTests before Claude finishes a turn.

- Does nothing until premake5.lua exists.
- Skips when no source or build file changed since the last passing run.
- On failure, exit 2 sends the output back to Claude to fix. If this stop
  was already caused by a failure (stop_hook_active), it only reports, so
  Claude is never trapped in a loop.
"""
import json
import os
import subprocess
import sys

WATCH_DIRS = ["include", "src", "tests"]
WATCH_FILES = ["premake5.lua"]
STAMP = os.path.join("build", ".verify_ok")
TAIL = 60  # lines of output to show on failure


def newest_mtime(root):
    newest = 0.0
    for name in WATCH_FILES:
        p = os.path.join(root, name)
        if os.path.isfile(p):
            newest = max(newest, os.path.getmtime(p))
    for d in WATCH_DIRS:
        for dirpath, _, files in os.walk(os.path.join(root, d)):
            for f in files:
                newest = max(newest, os.path.getmtime(os.path.join(dirpath, f)))
    return newest


def run(cmd, root, timeout):
    try:
        r = subprocess.run(cmd, cwd=root, capture_output=True, text=True, timeout=timeout)
        return r.returncode, (r.stdout + r.stderr)
    except FileNotFoundError:
        return 127, f"command not found: {cmd[0]}"
    except subprocess.TimeoutExpired:
        return 124, f"timed out after {timeout}s: {' '.join(cmd)}"


def fail(step, out, active):
    lines = out.strip().splitlines()[-TAIL:]
    print(f"verify.py: {step} failed.\n" + "\n".join(lines), file=sys.stderr)
    sys.exit(0 if active else 2)


def main():
    try:
        data = json.load(sys.stdin)
    except Exception:
        data = {}
    active = bool(data.get("stop_hook_active"))
    root = os.environ.get("CLAUDE_PROJECT_DIR") or data.get("cwd") or os.getcwd()
    if not os.path.isfile(os.path.join(root, "premake5.lua")):
        sys.exit(0)

    stamp = os.path.join(root, STAMP)
    if os.path.isfile(stamp) and os.path.getmtime(stamp) >= newest_mtime(root):
        sys.exit(0)

    # premake5 5.0-beta3+ calls the action "gmake"; older betas use "gmake2".
    code, out = run(["premake5", "gmake"], root, 60)
    if code != 0:
        code, out = run(["premake5", "gmake2"], root, 60)
    if code != 0:
        fail("premake5", out, active)

    jobs = str(os.cpu_count() or 4)
    code, out = run(["make", "-C", "build", "config=debug", "-j", jobs], root, 300)
    if code != 0:
        fail("build (Debug)", out, active)

    tests = os.path.join(root, "bin", "Debug", "SnakeTests")
    if not os.path.isfile(tests):
        fail("tests", f"{tests} was not built.", active)
    code, out = run([tests], root, 120)
    if code != 0:
        fail(f"SnakeTests (exit {code})", out, active)

    os.makedirs(os.path.dirname(stamp), exist_ok=True)
    with open(stamp, "w") as f:
        f.write("ok\n")
    sys.exit(0)


if __name__ == "__main__":
    main()
