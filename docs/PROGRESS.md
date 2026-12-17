# Progress

Updated 2026-12-16. Presentation 2026-12-17, 18:00.

## State
- Hooks in `.claude/hooks/` installed and tested. Stray unused file
  `.claude/hooks/guard_pit.py`; `__pycache__/` there is gitignored.
- raylib 6.2 in `vendor/raylib/`, linked statically.
- Requirements: 29 Done, 6 In progress, 4 Not started.

## Core (SnakeCore, no raylib)
- `Grid`: per-cell cost 1..5.
- `Direction`, `Snake`: 4-way moves, body as deque (head first).
- `Hotzone`: diamond gradient 5..1, random placement away from the snake.
- `Game`: rules (walls, body incl. tail), fruit and power-up spawning,
  AI mode with 10 s elapsed-time countdown, fixed 1/8 s steps, AI policy hook
  called before every AI step, `Load(GameSetup)` for tests and scenarios.
- `Pathfinder`: Dijkstra, key (cost, moves) or (moves, cost) for comparison.
- `AiPilot`: plans from scratch each step; target = cheapest fruit; first
  step only; fallback = safe move with most space; keeps last plan for overlay.

## Tests
- 60 tests, 3443 checks, all pass in Debug and Release (~2.5 s Debug).
- Cross-checked against Bellman-Ford on 500 random grids. A BFS mutant
  (every cost 1) fails 10 tests.

## App (SnakeGame)
- `App`: window 1260x784, keys (arrows/WASD, R after game over, 1/2/3
  presets, V overlay), installs `AiPilot` as the game's AI policy.
- `Renderer` + `Theme`: cost-coloured board, snake, fruit, route overlay,
  HUD (score, mode, AI countdown), side panel (legend, route costs, controls).
- Checked by rendering fixed states to PNG. Live key presses not yet
  checked (the window must be in front to get keys).
- A round waits for the first move key (prompt on the board); checked in
  the live window: snake still at the start after 3 s.

## Build
```
premake5 gmake
make -C build config=debug
bin/Debug/SnakeTests
bin/Debug/SnakeGame
```

## Plan
1. ~~premake5 workspace with three projects that build.~~ Done.
2. ~~Core rules: hotzones, snake, fruit, power-up timer.~~ Done.
3. ~~Core: Dijkstra and AI step choice.~~ Done.
4. ~~App: input, rendering, HUD, legend, route overlay (UI).~~ Done.
5. Debug scenarios (DEMO-1).
6. README and GIF (DOC).
