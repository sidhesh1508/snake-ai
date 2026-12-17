#!/usr/bin/env python3
"""PreToolUse hook for Bash.

Allows only read-only git commands (status, diff, log, show) and blocks
every gh command. The user performs all other git and GitHub operations.
Exit 2 blocks the command and shows the reason to Claude.
"""
import json
import re
import shlex
import sys

ALLOWED = {"status", "diff", "log", "show"}
# git global options that take their value as the next word
OPTS_WITH_VALUE = {"-C", "-c", "--git-dir", "--work-tree", "--namespace"}
# words that run the next word as a command
WRAPPERS = {"sudo", "env", "command", "exec", "time", "nohup", "xargs", "builtin"}
SHELLS = {"sh", "bash", "zsh", "dash"}


def block(reason):
    print(f"Blocked by guard_git.py: {reason}", file=sys.stderr)
    sys.exit(2)


def split_segments(cmd):
    # Split on shell control operators and command substitution starts.
    return re.split(r"\|\||&&|[;|&\n(){}]|\$\(|`", cmd)


def check_words(words):
    while words and (re.match(r"^[A-Za-z_]\w*=", words[0]) or words[0] in WRAPPERS):
        words = words[1:]
    if not words:
        return
    prog = words[0].rsplit("/", 1)[-1]
    if prog in SHELLS and "-c" in words:
        idx = words.index("-c")
        if idx + 1 < len(words):
            check_command(words[idx + 1])
        return
    if prog == "gh":
        block("gh commands are reserved for the user.")
    if prog == "git":
        i = 1
        while i < len(words) and words[i].startswith("-"):
            i += 2 if words[i] in OPTS_WITH_VALUE else 1
        sub = words[i] if i < len(words) else ""
        if sub not in ALLOWED:
            block(f"'git {sub or '(no subcommand)'}' is not allowed. "
                  "Only git status, diff, log and show may run.")


def check_command(cmd):
    for seg in split_segments(cmd):
        try:
            words = shlex.split(seg)
        except ValueError:
            words = seg.split()
        check_words(words)


def main():
    try:
        data = json.load(sys.stdin)
        cmd = data.get("tool_input", {}).get("command", "")
    except Exception as exc:  # fail closed
        block(f"could not read hook input ({exc}).")
    if not isinstance(cmd, str):
        block("command is not a string.")
    check_command(cmd)
    # Second, coarse pass on the raw text: catches git hidden in quoting
    # the parser above did not unwrap (for example eval "git push").
    opt = r"(?:\s+(?:-C|-c|--git-dir|--work-tree|--namespace)\s+\S+|\s+-{1,2}[\w-]+(?:=\S+)?)"
    for m in re.finditer(r"(?<![\w./-])git" + opt + r"*\s+([a-z][\w-]*)", cmd):
        sub = m.group(1)
        if sub not in ALLOWED:
            block(f"'git {sub}' found in the command. "
                  "Only git status, diff, log and show may run.")
    if re.search(r"(?<![\w.-])gh\s", cmd):
        block("gh commands are reserved for the user.")
    sys.exit(0)


if __name__ == "__main__":
    main()
