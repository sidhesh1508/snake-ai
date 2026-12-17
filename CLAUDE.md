# AI-Powered Snake (C++ and raylib)
- `Project_Spec.md` is the only source of requirements.
- `docs/REQUIREMENTS.md`: requirement IDs, status, evidence.
- `docs/DECISIONS.md`: my answers to open questions.
- `docs/PROGRESS.md`: current state, under 60 lines.

## Layout
- Headers go in `include/`, source files in `src/`. Never mix them.
- `core/`: game state and pathfinding, no raylib.
- `app/`: window, input, rendering.
- `src/main.cpp`: only creates the application and runs it. No game logic,
  input, rendering, or raylib calls.
- `vendor/raylib/`: downloaded files, never edited. Check raylib calls
  against `vendor/raylib/include/raylib.h`.

## Build (premake5)
- Workspace `SnakeAI`, configurations Debug and Release.
- Generated files in `build/`, binaries in `bin/%{cfg.buildcfg}`.
- `SnakeCore`: static library from core. No raylib include path.
- `SnakeGame`: app and main.cpp. Links SnakeCore and raylib.
- `SnakeTests`: tests/. Links SnakeCore only. Plain C++, no test framework.
  Exits nonzero if any test fails or no tests ran.

## Decisions
- BASE: new code, no class project available
- Boundary rule: [FILL]
- Grid sizes and resize method: [FILL]
- Controls: [FILL]
- Platform: macOS, Apple Clang, raylib 6.2 prebuilt release
- Algorithm: Dijkstra
- Approved optional features: route overlay with total cost, debug scenarios
- Out of scope: Section 8 bonus

Anything not in the spec or Decisions is out of scope. If unclear, ask.

## Git
I perform every git and GitHub operation. You may only run git status, diff,
log, and show. After every step that changes files, give:

COMMIT ADVICE: COMMIT or DO NOT COMMIT
Reason: one sentence
Message: imperative mood, under 72 characters, only what changed

Advise COMMIT only when the build and all tests pass and the uncommitted
changes form one complete unit of work. Omit Message for DO NOT COMMIT.
- COMMIT: stop and wait until I say "continue".
- DO NOT COMMIT: say what is missing, then carry on with the next step.