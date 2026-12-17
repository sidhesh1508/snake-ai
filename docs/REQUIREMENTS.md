# Requirements

Source: `Project_Spec.md` (section numbers in brackets). Status values:
Not started, In progress, Done. Evidence names the test or demo that proves it.

## Base game [3.1]
| ID | Requirement | Status | Evidence |
|----|-------------|--------|----------|
| BASE-1 | Grid supports different sizes; resizing works at runtime | In progress | Core: `Game_EveryPresetBuildsMatchingGridAndHotzones`. App: keys 1/2/3 call `App::NewGame`; all 3 presets render. Live key press not yet checked |
| BASE-2 | Player moves the snake with the keyboard | In progress | Core: `Game_ReversalInputIsIgnored`, `Game_LastAcceptedPressBeforeStepWins`, `Game_StartWaitHoldsUntilFirstMoveKey`. App: arrows + WASD in `App::HandleInput`. Live key press not yet checked |
| BASE-3 | Fruit spawns and is eaten; snake grows; score is tracked | Done | `Game_EatingRegularFruitGrowsAndScores`, `Game_FruitOnlySpawnsOnFreeCells`; score in HUD (render check 2026-12-16 (Renderer drawn to PNG)) |
| BASE-4 | Collision with own body and with the boundary rule | Done | `Game_HittingWallEndsGame`, `Game_HittingBodyEndsGame` |
| BASE-5 | Game over and restart | In progress | Core: `Game_RestartResetsRound`. Game-over overlay renders; R in `App::HandleInput`. Live key press not yet checked |
| BASE-6 | Human mode stays fully playable with the AI features present | In progress | Game window runs in Human mode with the AI overlay on; needs a manual play check |

## AI power-up [3.2]
| ID | Requirement | Status | Evidence |
|----|-------------|--------|----------|
| PWR-1 | Game starts in Human mode | Done | `Game_StartsInHumanModePlayingWithOneFruit` |
| PWR-2 | Regular fruit and a visually distinct power-up fruit; neither spawns on the snake | In progress | Spawn rule: `Game_FruitOnlySpawnsOnFreeCells`, `Game_PowerUpAppearsAfterEveryThirdRegularFruit`. Power-up shape seen in legend only; board check in step 5 scenario |
| PWR-3 | Eating a power-up starts AI mode at once, for 10 s of elapsed gameplay time | Done | `Game_EatingPowerUpStartsAiForTenSeconds`, `Game_AiLastsTenSecondsOfElapsedTimeAtAnyFrameRate` |
| PWR-4 | Player movement input is ignored while the AI is in control | Done | `Game_PlayerInputIgnoredDuringAi` |
| PWR-5 | AI keeps collecting fruit until the timer ends | Done | `Ai_CollectsSeveralFruitsDuringOnePowerUp`; `App::NewGame` installs `AiPilot::NextMove` as the game's AI policy |
| PWR-6 | On expiry, control returns to the player; score, length, position kept | Done | `Game_AiKeepsStateWhenControlReturns` |
| PWR-7 | Eating a power-up during AI mode resets the timer to 10 s | Done | `Game_PowerUpDuringAiResetsCountdown` |
| PWR-8 | Mode and countdown shown; timer uses elapsed time, not frame count | Done | `Game_AiLastsTenSecondsOfElapsedTimeAtAnyFrameRate`; HUD badge "MODE: AI 8.5 s" with countdown bar (render check 2026-12-16 (Renderer drawn to PNG)) |

## Weighted grid and hotzones [3.3]
| ID | Requirement | Status | Evidence |
|----|-------------|--------|----------|
| GRID-1 | Integer cell costs 1..5 stored as game data and read by pathfinding | Done | tests/test_grid.cpp; `FindRoute` reads `Grid::Cost`. Replacing it with 1 fails 10 tests |
| GRID-2 | At least one hotzone: high-cost center, costs falling toward its edge to 1 | Done | `Hotzone_MatchesSpecExample`, `Hotzone_PlacementAvoidsCellsAndKeepsGradient` |
| GRID-3 | Hotzone cost levels visibly distinct, with a legend | Done | Cost colours 1..5 and numbers on cells, CELL COST legend (render check 2026-12-16 (Renderer drawn to PNG)) |
| GRID-4 | Every cell is traversable; cost is never a wall | Done | `Game_StepRateIsEightPerSecondEvenInHotzones` (snake drives through a cost-5 zone) |
| GRID-5 | Costs do not change speed, score or health in Human mode | Done | `Game_StepRateIsEightPerSecondEvenInHotzones` |
| GRID-6 | Cost data and its display stay consistent when the grid size changes | Done | `Game_EveryPresetBuildsMatchingGridAndHotzones`; 16x12, 24x18, 32x24 render with matching cost display (render check 2026-12-16 (Renderer drawn to PNG)) |

## Pathfinding [3.4]
| ID | Requirement | Status | Evidence |
|----|-------------|--------|----------|
| PATH-1 | Start is the head cell; goal is the selected target fruit | Done | `Ai_FirstMoveFollowsCheapestRouteAroundHotzone` |
| PATH-2 | Whole body, tail included, is an obstacle | Done | `Ai_RouteNeverEntersBodyIncludingTail`, `Path_BlockedCellsAreAvoided` |
| PATH-3 | Only legal moves: four directions, no reversal, boundary rule respected | Done | `Path_MatchesBellmanFordOnRandomGrids` (route validity), `Ai_LongPlayNeverChoosesUnsafeMoveOrBlockedRoute` |
| PATH-4 | Route has lowest total cost; step cost = cost of entered cell; start excluded | Done | `Path_SpecExampleCheapestBeatsShortest`, `Path_StartCellIsNotCounted`, `Path_MatchesBellmanFordOnRandomGrids` |
| PATH-5 | Replan before every AI step and execute only the first step | Done | `Ai_ReplansBeforeEveryAiStep` (plans == steps); app policy = `AiPilot::NextMove`; panel showed 12 replans after 12 AI steps |
| PATH-6 | Retarget after eating a fruit or when the target changes | Done | `Ai_CollectsSeveralFruitsDuringOnePowerUp`; target chosen fresh in every plan |
| PATH-7 | No route: take a legal collision-free move if any, else normal game over; never crash or freeze | Done | `Ai_UnreachableFruitTakesSafeFallbackMove`, `Ai_NoSafeMoveGivesNoMoveAndNormalGameOver` |
| PATH-8 | Own Dijkstra implementation in C++, no external pathfinding library | Done | src/core/Pathfinder.cpp (own Dijkstra, std::priority_queue only) |

## Visual feedback [3.5]
| ID | Requirement | Status | Evidence |
|----|-------------|--------|----------|
| UI-1 | Snake, regular fruit and power-up fruit drawn distinctly | In progress | Snake (green human / cyan AI) and fruit drawn (render check 2026-12-16 (Renderer drawn to PNG)). Power-up on the board: step 5 scenario |
| UI-2 | Weighted cells and hotzones drawn by cost level | Done | Hotzone cells coloured by cost with numbers (render check 2026-12-16 (Renderer drawn to PNG)) |
| UI-3 | Score and mode (Human or AI) shown | Done | HUD score and MODE: HUMAN / AI badge (render check 2026-12-16 (Renderer drawn to PNG)) |
| UI-4 | Remaining AI time shown | Done | AI badge shows remaining seconds and a shrinking bar (render check 2026-12-16 (Renderer drawn to PNG)) |
| UI-5 | (Approved optional) Planned route overlay with its total cost | Done | Cyan cheapest route + target ring; panel shows cheapest and fewest-moves cost/moves; V hides it (render check 2026-12-16 (Renderer drawn to PNG)) |

## Technical [4]
| ID | Requirement | Status | Evidence |
|----|-------------|--------|----------|
| TECH-1 | C++ and raylib; game state, pathfinding and rendering separated | Done | SnakeCore has no raylib path; rendering only in `src/app/Renderer.cpp`; layout.py hook enforces it |
| TECH-2 | No hardcoded routes, no fixed grid size | Done | Routes from `FindRoute` each step; grid size from `GameConfig`, 3 presets; renderer scales cells to the grid |
| TECH-3 | Builds and runs from the README instructions | Not started | |

## Submission and demo [5, 6]
| ID | Requirement | Status | Evidence |
|----|-------------|--------|----------|
| DOC-1 | README: description, build/run, controls and power-up, algorithm, GIF, credits | Not started | |
| DOC-2 | Animated GIF embedded in README showing power-up, AI play and hotzones | Not started | |
| DEMO-1 | (Approved optional) Debug scenarios: cheapest route differs from shortest, unreachable fruit, grid sizes | Not started | |
