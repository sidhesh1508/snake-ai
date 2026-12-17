#include <cstdlib>
#include <random>
#include <vector>

#include "core/Direction.h"
#include "core/Game.h"
#include "core/Grid.h"
#include "core/Hotzone.h"
#include "testing/TestHarness.h"

using snake::Cell;
using snake::Grid;
using snake::Hotzone;

namespace {

// True if every cell costs 1..5, and every cell above 1 that is not a peak
// has an orthogonal neighbour exactly one higher (a stepwise gradient).
bool IsValidGradient(const Grid& g) {
    for (int y = 0; y < g.Height(); ++y) {
        for (int x = 0; x < g.Width(); ++x) {
            const int c = g.Cost({x, y});
            if (c < Grid::kMinCost || c > Grid::kMaxCost) return false;
            if (c == Grid::kMinCost || c == Grid::kMaxCost) continue;
            bool hasHigher = false;
            for (snake::Direction d : snake::kAllDirections) {
                const Cell n = snake::Step({x, y}, d);
                if (g.InBounds(n) && g.Cost(n) == c + 1) hasHigher = true;
            }
            if (!hasHigher) return false;
        }
    }
    return true;
}

}  // namespace

TEST(Hotzone_MatchesSpecExample) {
    // Project_Spec.md section 3.3 example, 9x9 with the center at 5.
    const int expected[9][9] = {
        {1, 1, 1, 1, 1, 1, 1, 1, 1}, {1, 1, 1, 1, 2, 1, 1, 1, 1}, {1, 1, 1, 2, 3, 2, 1, 1, 1},
        {1, 1, 2, 3, 4, 3, 2, 1, 1}, {1, 2, 3, 4, 5, 4, 3, 2, 1}, {1, 1, 2, 3, 4, 3, 2, 1, 1},
        {1, 1, 1, 2, 3, 2, 1, 1, 1}, {1, 1, 1, 1, 2, 1, 1, 1, 1}, {1, 1, 1, 1, 1, 1, 1, 1, 1},
    };
    Grid g(9, 9);
    snake::BuildCostMap(g, {Hotzone{{4, 4}, 5}});
    bool same = true;
    for (int y = 0; y < 9; ++y)
        for (int x = 0; x < 9; ++x) same = same && g.Cost({x, y}) == expected[y][x];
    CHECK(same);
}

TEST(Hotzone_ClippedAtGridEdge) {
    Grid g(5, 5);
    snake::BuildCostMap(g, {Hotzone{{0, 0}, 5}});
    CHECK(g.Cost({0, 0}) == 5);
    CHECK(g.Cost({1, 0}) == 4);
    CHECK(g.Cost({1, 1}) == 3);
    CHECK(g.Cost({4, 0}) == 1);
    CHECK(IsValidGradient(g));
}

TEST(Hotzone_OverlapKeepsHigherCost) {
    Grid g(12, 5);
    snake::BuildCostMap(g, {Hotzone{{3, 2}, 5}, Hotzone{{7, 2}, 5}});
    CHECK(g.Cost({5, 2}) == 3);  // 2 steps from both centers
    CHECK(g.Cost({3, 2}) == 5);
    CHECK(g.Cost({7, 2}) == 5);
    CHECK(IsValidGradient(g));
}

TEST(Hotzone_PlacementAvoidsCellsAndKeepsGradient) {
    for (unsigned seed = 1; seed <= 50; ++seed) {
        for (const snake::GridPreset& p : snake::kGridPresets) {
            Grid g(p.width, p.height);
            std::mt19937 rng(seed);
            const std::vector<Cell> avoid = {{p.width / 2, p.height / 2},
                                             {p.width / 2 - 1, p.height / 2},
                                             {p.width / 2 - 2, p.height / 2}};
            const auto zones = snake::PlaceHotzones(g, p.hotzones, 5, rng, avoid);
            snake::BuildCostMap(g, zones);
            CHECK(static_cast<int>(zones.size()) == p.hotzones);
            for (const Cell& a : avoid) CHECK(g.Cost(a) == 1);
            for (const Hotzone& z : zones) CHECK(g.Cost(z.center) == 5);
            CHECK(IsValidGradient(g));
        }
    }
}

TEST(Hotzone_PlacedZonesAreSpacedApartWhenRoom) {
    Grid g(32, 24);
    std::mt19937 rng(7);
    const auto zones = snake::PlaceHotzones(g, 3, 5, rng, {});
    CHECK(zones.size() == 3);
    for (std::size_t i = 0; i < zones.size(); ++i)
        for (std::size_t j = i + 1; j < zones.size(); ++j) {
            const int d = std::abs(zones[i].center.x - zones[j].center.x) +
                          std::abs(zones[i].center.y - zones[j].center.y);
            CHECK(d >= 8);
        }
}

TEST(Hotzone_FullDiamondFitsOnGrid) {
    for (unsigned seed = 1; seed <= 30; ++seed) {
        Grid g(16, 12);
        std::mt19937 rng(seed);
        for (const Hotzone& z : snake::PlaceHotzones(g, 1, 5, rng, {})) {
            CHECK(z.center.x >= 4 && z.center.x <= 11);
            CHECK(z.center.y >= 4 && z.center.y <= 7);
        }
    }
}
