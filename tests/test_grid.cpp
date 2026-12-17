#include "core/Grid.h"
#include "testing/TestHarness.h"

using snake::Cell;
using snake::Grid;

TEST(Grid_NewGridHasSizeAndAllCostsOne) {
    Grid g(16, 12);
    CHECK(g.Width() == 16);
    CHECK(g.Height() == 12);
    CHECK(g.CellCount() == 192);
    bool allOne = true;
    for (int y = 0; y < g.Height(); ++y)
        for (int x = 0; x < g.Width(); ++x) allOne = allOne && g.Cost({x, y}) == 1;
    CHECK(allOne);
}

TEST(Grid_SizeBelowOneIsRaisedToOne) {
    Grid g(0, -3);
    CHECK(g.Width() == 1);
    CHECK(g.Height() == 1);
}

TEST(Grid_InBoundsAtEdges) {
    Grid g(4, 3);
    CHECK(g.InBounds({0, 0}));
    CHECK(g.InBounds({3, 2}));
    CHECK(!g.InBounds({-1, 0}));
    CHECK(!g.InBounds({0, -1}));
    CHECK(!g.InBounds({4, 0}));
    CHECK(!g.InBounds({0, 3}));
}

TEST(Grid_SetCostAcceptsOneToFiveOnly) {
    Grid g(4, 3);
    CHECK(g.SetCost({1, 1}, 5));
    CHECK(g.Cost({1, 1}) == 5);
    CHECK(!g.SetCost({1, 1}, 0));
    CHECK(!g.SetCost({1, 1}, 6));
    CHECK(g.Cost({1, 1}) == 5);
    CHECK(!g.SetCost({9, 9}, 3));
}

TEST(Grid_IndexIsRowMajor) {
    Grid g(4, 3);
    CHECK(g.Index({0, 0}) == 0);
    CHECK(g.Index({3, 0}) == 3);
    CHECK(g.Index({0, 1}) == 4);
    CHECK(g.Index({3, 2}) == 11);
}

TEST(Grid_ResetCostsSetsAllBackToOne) {
    Grid g(4, 3);
    g.SetCost({2, 2}, 4);
    g.ResetCosts();
    CHECK(g.Cost({2, 2}) == 1);
}
