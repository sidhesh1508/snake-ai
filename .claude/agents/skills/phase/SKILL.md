---
name: phase
description: Run one implementation phase
argument-hint: "[1-6]"
disable-model-invocation: true
---
Run phase $0.
1: build setup and base game (3.1, 4)
2: weighted grid and hotzones (3.3)
3: pathfinding (3.4)
4: power-up, modes, timer (3.2)
5: visual feedback and debug scenarios (3.5, 6)
6: README with a marked GIF placeholder (5)

Run these in order, waiting for each subagent to finish:
1. If docs/ is missing, create REQUIREMENTS.md, DECISIONS.md, and PROGRESS.md
   from the approved plan. If the previous phase is uncommitted, commit it.
   Running this command is my approval of that phase.
2. spec-analyst: produce the brief. If it returns questions, ask me and stop.
3. implementer: pass it the full brief.
4. test-engineer: pass it the brief and the list of changed files.
5. spec-auditor: audit this phase. Send failures back to implementer, then
   repeat steps 4 and 5.
6. Update docs/REQUIREMENTS.md and docs/PROGRESS.md.
7. Report evidence, NEEDS USER CHECK steps, and open questions. Stop.

## Phase 1 setup
After step 2, if vendor/raylib/ is missing, run exactly:

```bash
mkdir -p vendor/raylib
curl -fL -o /tmp/raylib.tar.gz https://github.com/raysan5/raylib/releases/download/6.2/raylib-6.2_macos.tar.gz
tar -xzf /tmp/raylib.tar.gz -C vendor/raylib --strip-components=1
rm -f vendor/raylib/lib/*.dylib
```

Confirm that vendor/raylib/include/raylib.h and vendor/raylib/lib/libraylib.a
exist. If the download fails, stop and show me the error. Do not substitute
another version or source.

Create premake5.lua from the Build section of CLAUDE.md. SnakeGame links
raylib plus the Cocoa, IOKit, CoreVideo, and OpenGL frameworks.