# Snake AI

<!-- Save the demo as docs/gameplay.gif, then uncomment the image below. -->
<!-- ![Snake AI gameplay showing the pilot navigating around high-cost cells](docs/gameplay.gif) -->

A C++17 Snake game built with raylib. Collect a power-up to hand control to the AI for 10 seconds. Toggle the route overlay to see when a longer path to fruit costs less than a direct one.

## Controls

| Key | Action |
| --- | --- |
| Arrow keys or WASD | Start moving and steer |
| 1 / 2 / 3 | Start a new round on a 16×12, 24×18 or 32×24 board |
| V | Toggle the planned route |
| R | Restart after game over |

## How the pilot works

Each cell costs 1–5 to enter. Hotzones raise the cost near their centers. Before each move, the pilot runs Dijkstra’s algorithm on the four-directional grid, treating the snake’s body as blocked. It targets the reachable fruit with the lowest total path cost, breaking ties by choosing fewer moves.

The pilot follows one step, then recalculates as the snake moves. If no fruit is reachable, it chooses the safe move with the most accessible space, favoring cheaper cells on ties.

## Build and run

**Windows** · Install Visual Studio 2026 with Desktop development with C++, MSVC v145, a Windows SDK and Premake 5 with VS 2026 support. Run from the project root in Developer PowerShell.

```powershell
premake5 vs2026
msbuild build/SnakeAI.slnx /p:Configuration=Debug /p:Platform=Win32
.\bin\Debug\SnakeTests.exe
.\bin\Debug\SnakeGame.exe
```

For F5 debugging, open `build/SnakeAI.slnx` and select **SnakeGame** as the startup project. The bundled raylib 6.0 library targets Win32 (x86). Both configurations use the release DLL runtime to match it.

**macOS** · Install Xcode Command Line Tools and Premake 5. The build links the bundled raylib 6.2 static archive.

```sh
premake5 gmake
make -C build config=debug
./bin/Debug/SnakeTests
./bin/Debug/SnakeGame
```

For an optimized build, change `Debug` to `Release` and `config=debug` to `config=release` where applicable.

## Project structure

| Target | Source | Responsibility |
| --- | --- | --- |
| SnakeCore | `src/core/` | Fixed-step simulation at 8 moves per second, collision detection, grid costs and pathfinding |
| SnakeGame | `src/app/`, `src/main.cpp` | raylib window, input, rendering and route overlay |
| SnakeTests | `tests/` | 60 headless C++ tests covering game rules, pathfinding and AI decisions |

Headers live in `include/`. Edit `premake5.lua` to change build settings, then regenerate the project files. SnakeCore and SnakeTests run independently of raylib.
