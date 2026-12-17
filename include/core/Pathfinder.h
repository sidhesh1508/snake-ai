#pragma once

#include <vector>

#include "core/Grid.h"

namespace snake {

// What a route is optimised for. Both use Dijkstra's algorithm with a
// two-part key; the second part only breaks ties.
enum class RouteMetric {
    LowestCost,   // minimise total traversal cost, then number of moves
    FewestSteps,  // minimise number of moves, then total cost (for comparison)
};

struct Route {
    bool found = false;
    std::vector<Cell> cells;  // cells entered, in order; start excluded; last is the goal
    int totalCost = 0;        // sum of the costs of the entered cells

    int Steps() const { return static_cast<int>(cells.size()); }
};

// Dijkstra over the four orthogonal moves from `start` to the nearest of
// `goals` under `metric`. The cost of a move is the cost of the cell entered;
// the start cell is not counted. Cells with blocked[grid.Index(cell)] true are
// never entered (the start cell itself is not checked). Goals that are blocked,
// off the grid or equal to `start` are ignored. Returns found = false if no
// goal can be reached.
Route FindRoute(const Grid& grid, Cell start, const std::vector<bool>& blocked,
                const std::vector<Cell>& goals, RouteMetric metric = RouteMetric::LowestCost);

// Sum of the costs of `cells` (the cells a route enters).
int RouteCost(const Grid& grid, const std::vector<Cell>& cells);

}  // namespace snake
