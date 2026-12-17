#include <algorithm>
#include <climits>
#include <cstdlib>
#include <random>
#include <vector>

#include "core/Direction.h"
#include "core/Grid.h"
#include "core/Hotzone.h"
#include "core/Pathfinder.h"
#include "testing/TestHarness.h"

using snake::Cell;
using snake::Grid;
using snake::Route;
using snake::RouteMetric;

namespace {

std::vector<bool> NoneBlocked(const Grid& g) {
    return std::vector<bool>(static_cast<std::size_t>(g.CellCount()), false);
}

bool Adjacent(Cell a, Cell b) { return std::abs(a.x - b.x) + std::abs(a.y - b.y) == 1; }

// Route is legal: orthogonal single steps from start, on the grid, never
// through a blocked cell, no cell twice, ends on a goal, cost adds up.
bool IsValidRoute(const Grid& g, Cell start, const std::vector<bool>& blocked,
                  const std::vector<Cell>& goals, const Route& r) {
    if (!r.found || r.cells.empty()) return false;
    Cell prev = start;
    std::vector<bool> seen(static_cast<std::size_t>(g.CellCount()), false);
    seen[g.Index(start)] = true;
    for (const Cell& c : r.cells) {
        if (!g.InBounds(c) || !Adjacent(prev, c) || blocked[g.Index(c)] || seen[g.Index(c)])
            return false;
        seen[g.Index(c)] = true;
        prev = c;
    }
    if (std::find(goals.begin(), goals.end(), r.cells.back()) == goals.end()) return false;
    return snake::RouteCost(g, r.cells) == r.totalCost;
}

// Independent reference: Bellman-Ford relaxation of entered-cell costs
// (or of 1 per move when `unitCost`). Returns INT_MAX if unreachable.
int ReferenceBest(const Grid& g, Cell start, const std::vector<bool>& blocked,
                  const std::vector<Cell>& goals, bool unitCost) {
    std::vector<int> dist(static_cast<std::size_t>(g.CellCount()), INT_MAX);
    dist[g.Index(start)] = 0;
    for (int round = 0; round < g.CellCount(); ++round) {
        bool changed = false;
        for (int y = 0; y < g.Height(); ++y)
            for (int x = 0; x < g.Width(); ++x) {
                const int d = dist[g.Index({x, y})];
                if (d == INT_MAX) continue;
                for (snake::Direction dir : snake::kAllDirections) {
                    const Cell n = snake::Step({x, y}, dir);
                    if (!g.InBounds(n) || blocked[g.Index(n)]) continue;
                    const int nd = d + (unitCost ? 1 : g.Cost(n));
                    if (nd < dist[g.Index(n)]) {
                        dist[g.Index(n)] = nd;
                        changed = true;
                    }
                }
            }
        if (!changed) break;
    }
    int best = INT_MAX;
    for (const Cell& goal : goals)
        if (!(goal == start) && !blocked[g.Index(goal)]) best = std::min(best, dist[g.Index(goal)]);
    return best;
}

}  // namespace

TEST(Path_SpecExampleCheapestBeatsShortest) {
    // Project_Spec.md 3.4: Route A = 4 moves costing 1+5+5+1 = 12,
    // Route B = 6 moves costing 6. Route B must be chosen.
    Grid g(5, 2);
    g.SetCost({2, 1}, 5);
    g.SetCost({3, 1}, 5);
    const Cell start{0, 1};
    const Cell goal{4, 1};
    const Route cheapest = snake::FindRoute(g, start, NoneBlocked(g), {goal});
    CHECK(cheapest.found);
    CHECK(cheapest.totalCost == 6);
    CHECK(cheapest.Steps() == 6);
    const Route shortest = snake::FindRoute(g, start, NoneBlocked(g), {goal}, RouteMetric::FewestSteps);
    CHECK(shortest.found);
    CHECK(shortest.totalCost == 12);
    CHECK(shortest.Steps() == 4);
}

TEST(Path_StartCellIsNotCounted) {
    Grid g(3, 1);
    g.SetCost({0, 0}, 5);  // start cell
    g.SetCost({1, 0}, 3);
    const Route r = snake::FindRoute(g, {0, 0}, NoneBlocked(g), {{1, 0}});
    CHECK(r.found);
    CHECK(r.totalCost == 3);
    CHECK(r.Steps() == 1);
}

TEST(Path_HighCostCellIsTraversableWhenItIsCheapest) {
    // A cost-5 cell is not a wall: with no way around, the route goes through it.
    Grid g(3, 1);
    g.SetCost({1, 0}, 5);
    const Route r = snake::FindRoute(g, {0, 0}, NoneBlocked(g), {{2, 0}});
    CHECK(r.found);
    CHECK(r.totalCost == 6);
    CHECK((r.cells[0] == Cell{1, 0}));
}

TEST(Path_BlockedCellsAreAvoided) {
    // Wall of body cells at x=2 except a gap at y=3.
    Grid g(5, 4);
    std::vector<bool> blocked = NoneBlocked(g);
    for (int y = 0; y < 3; ++y) blocked[g.Index({2, y})] = true;
    const Route r = snake::FindRoute(g, {0, 0}, blocked, {{4, 0}});
    CHECK(IsValidRoute(g, {0, 0}, blocked, {{4, 0}}, r));
    CHECK(std::find(r.cells.begin(), r.cells.end(), Cell{2, 3}) != r.cells.end());
    CHECK(r.Steps() == 10);
}

TEST(Path_UnreachableGoalReturnsNotFound) {
    Grid g(5, 3);
    std::vector<bool> blocked = NoneBlocked(g);
    for (int y = 0; y < 3; ++y) blocked[g.Index({2, y})] = true;
    const Route r = snake::FindRoute(g, {0, 1}, blocked, {{4, 1}});
    CHECK(!r.found);
    CHECK(r.cells.empty());
}

TEST(Path_BlockedOrInvalidGoalsAreIgnored) {
    Grid g(4, 4);
    std::vector<bool> blocked = NoneBlocked(g);
    blocked[g.Index({3, 3})] = true;
    CHECK(!snake::FindRoute(g, {0, 0}, blocked, {{3, 3}}).found);
    CHECK(!snake::FindRoute(g, {0, 0}, blocked, {{9, 9}}).found);
    CHECK(!snake::FindRoute(g, {0, 0}, blocked, {{0, 0}}).found);
    CHECK(!snake::FindRoute(g, {0, 0}, blocked, {}).found);
}

TEST(Path_PicksCheapestOfSeveralGoalsNotNearest) {
    // Near goal sits behind a cost-5 cell; far goal is on cost-1 cells.
    Grid g(7, 1);
    g.SetCost({2, 0}, 5);
    g.SetCost({4, 0}, 5);
    const Cell start{3, 0};
    // Left goal (1,0): 5 + 1 = 6. Right goal (6,0): 5 + 1 + 1 = 7. Left wins.
    Route r = snake::FindRoute(g, start, NoneBlocked(g), {{6, 0}, {1, 0}});
    CHECK((r.cells.back() == Cell{1, 0}));
    CHECK(r.totalCost == 6);
    g.SetCost({1, 0}, 4);  // left now 5 + 4 = 9, right still 7
    r = snake::FindRoute(g, start, NoneBlocked(g), {{6, 0}, {1, 0}});
    CHECK((r.cells.back() == Cell{6, 0}));
    CHECK(r.totalCost == 7);
}

TEST(Path_EqualCostPrefersFewerMoves) {
    // Straight: 3 moves into costs 2,2,1 = 5. Detour along the bottom row:
    // 5 moves into cost-1 cells = 5. Same cost, so the 3-move route wins.
    Grid g(4, 2);
    g.SetCost({1, 0}, 2);
    g.SetCost({2, 0}, 2);
    const Route r = snake::FindRoute(g, {0, 0}, NoneBlocked(g), {{3, 0}});
    CHECK(r.totalCost == 5);
    CHECK(r.Steps() == 3);
}

TEST(Path_RoutesAroundHotzoneCenter) {
    Grid g(16, 12);
    snake::BuildCostMap(g, {snake::Hotzone{{7, 6}, 5}});
    const Cell start{2, 6};
    const Cell goal{12, 6};
    const Route cheap = snake::FindRoute(g, start, NoneBlocked(g), {goal});
    const Route shortest = snake::FindRoute(g, start, NoneBlocked(g), {goal}, RouteMetric::FewestSteps);
    CHECK(shortest.Steps() == 10);
    CHECK(shortest.totalCost == 26);  // straight through 1,2,3,4,5,4,3,2,1,1
    CHECK(cheap.totalCost < shortest.totalCost);
    CHECK(cheap.Steps() > shortest.Steps());
    CHECK(std::find(cheap.cells.begin(), cheap.cells.end(), Cell{7, 6}) == cheap.cells.end());
}

TEST(Path_MatchesBellmanFordOnRandomGrids) {
    std::mt19937 rng(12345);
    int compared = 0;
    for (int trial = 0; trial < 500; ++trial) {
        const int w = std::uniform_int_distribution<int>(2, 8)(rng);
        const int h = std::uniform_int_distribution<int>(2, 7)(rng);
        Grid g(w, h);
        std::uniform_int_distribution<int> costDist(1, 5);
        std::uniform_int_distribution<int> xDist(0, w - 1), yDist(0, h - 1);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) g.SetCost({x, y}, costDist(rng));
        std::vector<bool> blocked = NoneBlocked(g);
        std::bernoulli_distribution wall(0.25);
        for (std::size_t i = 0; i < blocked.size(); ++i) blocked[i] = wall(rng);
        const Cell start{xDist(rng), yDist(rng)};
        blocked[g.Index(start)] = true;  // like the snake's head: start may be "blocked"
        std::vector<Cell> goals;
        const int goalCount = std::uniform_int_distribution<int>(1, 3)(rng);
        for (int i = 0; i < goalCount; ++i) goals.push_back({xDist(rng), yDist(rng)});

        for (RouteMetric metric : {RouteMetric::LowestCost, RouteMetric::FewestSteps}) {
            const bool unit = metric == RouteMetric::FewestSteps;
            const int expected = ReferenceBest(g, start, blocked, goals, unit);
            const Route r = snake::FindRoute(g, start, blocked, goals, metric);
            if (expected == INT_MAX) {
                CHECK(!r.found);
            } else {
                CHECK(IsValidRoute(g, start, blocked, goals, r));
                CHECK((unit ? r.Steps() : r.totalCost) == expected);
                ++compared;
            }
        }
    }
    CHECK(compared > 300);  // enough reachable cases were actually compared
}
