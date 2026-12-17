# Decisions

Answers to questions the spec leaves open. "Confirmed" = chosen by me.
"Default" = proposed by Claude, stands unless I change it.

## Confirmed
| Topic | Decision |
|-------|----------|
| Base | New code; no class project available |
| Boundary rule | Walls: moving off the grid is game over. No wrapping |
| Grid sizes | Presets picked by key: 1 = 16x12, 2 = 24x18, 3 = 32x24. Window size fixed, cell size scales. Changing size restarts the round and regenerates hotzones |
| Controls | Arrow keys and WASD move. R restarts after game over |
| Round start | The snake holds still with a "press a key" prompt until the first accepted move key (not a reversal). Applies at launch, after R, and after 1/2/3 |
| Platform | macOS, Apple Clang, raylib 6.2 prebuilt release |
| Algorithm | Dijkstra |
| Optional features | Route overlay with total cost; debug scenarios |
| Out of scope | Section 8 bonus |

## Defaults (open to change)
| Topic | Default |
|-------|---------|
| Movement | Fixed step of 8 moves per second, from elapsed time. One direction change per step; reversing into the neck is ignored |
| Fruit | One regular fruit always on the grid |
| Power-up spawn | After every 3rd regular fruit eaten, one power-up appears if none is present. It stays until eaten or the round ends |
| AI target | Lowest route cost among all fruits (regular and power-up). Dijkstra runs from the head and stops at the first fruit settled |
| Unreachable target | Among legal, collision-free neighbours, take the one with the most reachable free cells (flood fill), then the lowest entry cost, then up, right, down, left. None left: normal game over |
| Equal-cost routes | Fewer moves wins; then a fixed, deterministic order |
| Cost comparison | The overlay also shows the fewest-moves route to the same fruit and its cost, to show why the cheapest route was chosen |
| Hotzones | Diamond shape, center 5, minus 1 per orthogonal step. Count scales with grid area (1 on 16x12, 2 on 24x18, 3 on 32x24). Placed randomly each round, never on the starting snake |
| Other keys | V toggles the route overlay. F1, F2, F3 load debug scenarios: cheapest vs shortest route, unreachable fruit, power-up timer reset |
| Body as obstacle | Every body cell including the tail blocks the route, as [3.4] states |
| Body collision rule | Entering any current body cell, tail included, is game over. Same rule for player and AI, so the AI's obstacles match the game's |
| Power-up fruit | Also grows the snake and scores 1, like a regular fruit |
| Mode switch | Power-up takes effect from the next step. When AI time ends, the snake keeps its current heading until the player turns |
| Frame time | Gameplay time per frame is capped at 0.25 s, so a stalled window cannot skip many steps at once |
| Starting snake | Length 3 at the grid center, heading right |
