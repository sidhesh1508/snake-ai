#pragma once

#include <optional>
#include <vector>

#include "core/Direction.h"
#include "core/Game.h"
#include "core/Pathfinder.h"

namespace snake {

// One AI decision, made from the current game state.
struct AiPlan {
    std::optional<Direction> move;  // nullopt: no legal, collision-free move exists
    Route route;                    // cheapest route to the chosen fruit (found=false if none)
    Route fewestSteps;              // fewest-moves route to the same fruit, for comparison
    bool usedFallback = false;      // no fruit reachable; `move` is a safe filler move
};

// Cells the AI may not enter: the whole snake body, tail included.
std::vector<bool> BlockedCells(const Game& game);

// Plans the next move from scratch. Pure: the same state gives the same plan.
// - Target: the fruit (regular or power-up) with the lowest route cost.
// - Move: the first step of that route.
// - No route: the safe neighbour with the most reachable free cells, then the
//   lowest entry cost, then the fixed order Up, Right, Down, Left.
// - No safe neighbour: no move (the game then ends by its normal rules).
AiPlan PlanMove(const Game& game);

// Game::AiPolicy adapter that replans before every step and remembers the
// last plan for the route overlay.
class AiPilot {
public:
    std::optional<Direction> NextMove(const Game& game);

    const AiPlan& LastPlan() const { return lastPlan_; }
    int PlanCount() const { return planCount_; }
    void Reset();

private:
    AiPlan lastPlan_;
    int planCount_ = 0;
};

}  // namespace snake
