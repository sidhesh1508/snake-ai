#include "core/Pathfinder.h"

#include <algorithm>
#include <climits>
#include <queue>

#include "core/Direction.h"

namespace snake {

namespace {

// Priority-queue entry. `primary` and `secondary` are (cost, steps) or
// (steps, cost) depending on the metric. `order` makes ties deterministic.
struct QueueEntry {
    int primary;
    int secondary;
    int order;
    int index;

    bool operator>(const QueueEntry& other) const {
        if (primary != other.primary) return primary > other.primary;
        if (secondary != other.secondary) return secondary > other.secondary;
        return order > other.order;
    }
};

}  // namespace

Route FindRoute(const Grid& grid, Cell start, const std::vector<bool>& blocked,
                const std::vector<Cell>& goals, RouteMetric metric) {
    Route route;
    const int cellCount = grid.CellCount();
    if (!grid.InBounds(start) || static_cast<int>(blocked.size()) != cellCount) return route;

    std::vector<bool> isGoal(static_cast<std::size_t>(cellCount), false);
    bool anyGoal = false;
    for (const Cell& goal : goals) {
        if (!grid.InBounds(goal) || goal == start || blocked[grid.Index(goal)]) continue;
        isGoal[grid.Index(goal)] = true;
        anyGoal = true;
    }
    if (!anyGoal) return route;

    std::vector<int> cost(static_cast<std::size_t>(cellCount), INT_MAX);
    std::vector<int> steps(static_cast<std::size_t>(cellCount), INT_MAX);
    std::vector<int> parent(static_cast<std::size_t>(cellCount), -1);
    std::vector<bool> settled(static_cast<std::size_t>(cellCount), false);

    auto key = [metric](int c, int s) {
        return metric == RouteMetric::LowestCost ? std::make_pair(c, s) : std::make_pair(s, c);
    };

    std::priority_queue<QueueEntry, std::vector<QueueEntry>, std::greater<QueueEntry>> open;
    int order = 0;
    const int startIndex = grid.Index(start);
    cost[startIndex] = 0;
    steps[startIndex] = 0;
    open.push({0, 0, order++, startIndex});

    int reached = -1;
    while (!open.empty()) {
        const QueueEntry entry = open.top();
        open.pop();
        const int index = entry.index;
        if (settled[index]) continue;  // stale entry: a better one was already settled
        settled[index] = true;
        if (isGoal[index]) {
            reached = index;
            break;
        }

        const Cell cell{index % grid.Width(), index / grid.Width()};
        for (Direction direction : kAllDirections) {
            const Cell next = Step(cell, direction);
            if (!grid.InBounds(next)) continue;
            const int nextIndex = grid.Index(next);
            if (blocked[nextIndex] || settled[nextIndex]) continue;

            const int newCost = cost[index] + grid.Cost(next);  // pay for the cell entered
            const int newSteps = steps[index] + 1;
            if (key(newCost, newSteps) < key(cost[nextIndex], steps[nextIndex])) {
                cost[nextIndex] = newCost;
                steps[nextIndex] = newSteps;
                parent[nextIndex] = index;
                const auto k = key(newCost, newSteps);
                open.push({k.first, k.second, order++, nextIndex});
            }
        }
    }
    if (reached < 0) return route;

    for (int index = reached; index != startIndex; index = parent[index]) {
        route.cells.push_back({index % grid.Width(), index / grid.Width()});
    }
    std::reverse(route.cells.begin(), route.cells.end());
    route.found = true;
    route.totalCost = cost[reached];
    return route;
}

int RouteCost(const Grid& grid, const std::vector<Cell>& cells) {
    int total = 0;
    for (const Cell& cell : cells) total += grid.Cost(cell);
    return total;
}

}  // namespace snake
