#include "core/AiPilot.h"

namespace snake {

namespace {

std::optional<Direction> DirectionTo(Cell from, Cell to) {
    for (Direction direction : kAllDirections) {
        if (Step(from, direction) == to) return direction;
    }
    return std::nullopt;
}

// Number of free cells reachable from `start` (included) without entering
// blocked cells. Flood fill over the four orthogonal moves.
int ReachableArea(const Grid& grid, const std::vector<bool>& blocked, Cell start) {
    std::vector<bool> seen = blocked;
    std::vector<Cell> stack = {start};
    seen[grid.Index(start)] = true;
    int count = 0;
    while (!stack.empty()) {
        const Cell cell = stack.back();
        stack.pop_back();
        ++count;
        for (Direction direction : kAllDirections) {
            const Cell next = Step(cell, direction);
            if (grid.InBounds(next) && !seen[grid.Index(next)]) {
                seen[grid.Index(next)] = true;
                stack.push_back(next);
            }
        }
    }
    return count;
}

std::optional<Direction> FallbackMove(const Game& game, const std::vector<bool>& blocked) {
    const Grid& grid = game.GetGrid();
    const Cell head = game.GetSnake().Head();
    std::optional<Direction> best;
    int bestArea = -1;
    int bestCost = 0;
    for (Direction direction : kAllDirections) {
        if (!game.IsSafeMove(direction)) continue;
        const Cell next = Step(head, direction);
        const int area = ReachableArea(grid, blocked, next);
        const int cost = grid.Cost(next);
        if (area > bestArea || (area == bestArea && cost < bestCost)) {
            best = direction;
            bestArea = area;
            bestCost = cost;
        }
    }
    return best;
}

}  // namespace

std::vector<bool> BlockedCells(const Game& game) {
    const Grid& grid = game.GetGrid();
    std::vector<bool> blocked(static_cast<std::size_t>(grid.CellCount()), false);
    for (const Cell& cell : game.GetSnake().Body()) {
        if (grid.InBounds(cell)) blocked[grid.Index(cell)] = true;
    }
    return blocked;
}

AiPlan PlanMove(const Game& game) {
    AiPlan plan;
    const Grid& grid = game.GetGrid();
    const Cell head = game.GetSnake().Head();
    const std::vector<bool> blocked = BlockedCells(game);

    std::vector<Cell> goals;
    for (const Fruit& fruit : game.Fruits()) goals.push_back(fruit.cell);

    plan.route = FindRoute(grid, head, blocked, goals, RouteMetric::LowestCost);
    if (plan.route.found) {
        plan.fewestSteps =
            FindRoute(grid, head, blocked, {plan.route.cells.back()}, RouteMetric::FewestSteps);
        plan.move = DirectionTo(head, plan.route.cells.front());
        return plan;
    }
    plan.usedFallback = true;
    plan.move = FallbackMove(game, blocked);
    return plan;
}

std::optional<Direction> AiPilot::NextMove(const Game& game) {
    lastPlan_ = PlanMove(game);
    ++planCount_;
    return lastPlan_.move;
}

void AiPilot::Reset() {
    lastPlan_ = AiPlan{};
    planCount_ = 0;
}

}  // namespace snake
