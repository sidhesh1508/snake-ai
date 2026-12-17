#include "core/Hotzone.h"

#include <algorithm>
#include <cstdlib>

namespace snake {

namespace {

int Manhattan(Cell a, Cell b) { return std::abs(a.x - b.x) + std::abs(a.y - b.y); }

int ClampPeak(int peak) { return std::clamp(peak, Grid::kMinCost + 1, Grid::kMaxCost); }

// Random attempts per zone before giving up on a constraint.
constexpr int kAttempts = 300;

}  // namespace

int HotzoneCostAt(const Hotzone& zone, Cell cell) {
    return std::max(Grid::kMinCost, ClampPeak(zone.peak) - Manhattan(zone.center, cell));
}

void ApplyHotzone(Grid& grid, const Hotzone& zone) {
    const int radius = ClampPeak(zone.peak) - Grid::kMinCost;  // cost reaches 1 here
    for (int dy = -radius; dy <= radius; ++dy) {
        for (int dx = -radius; dx <= radius; ++dx) {
            const Cell cell{zone.center.x + dx, zone.center.y + dy};
            if (!grid.InBounds(cell)) continue;
            const int cost = HotzoneCostAt(zone, cell);
            if (cost > grid.Cost(cell)) grid.SetCost(cell, cost);
        }
    }
}

void BuildCostMap(Grid& grid, const std::vector<Hotzone>& zones) {
    grid.ResetCosts();
    for (const Hotzone& zone : zones) ApplyHotzone(grid, zone);
}

std::vector<Hotzone> PlaceHotzones(const Grid& grid, int count, int peak, std::mt19937& rng,
                                   const std::vector<Cell>& avoid) {
    peak = ClampPeak(peak);
    const int radius = peak - Grid::kMinCost;
    // Keep the full diamond on the grid if it fits; otherwise allow any cell.
    const int marginX = (grid.Width() > 2 * radius) ? radius : 0;
    const int marginY = (grid.Height() > 2 * radius) ? radius : 0;
    std::uniform_int_distribution<int> pickX(marginX, grid.Width() - 1 - marginX);
    std::uniform_int_distribution<int> pickY(marginY, grid.Height() - 1 - marginY);

    // A cell keeps cost 1 when it is at least `radius` steps from the center.
    auto clearOfAvoid = [&](Cell center) {
        return std::all_of(avoid.begin(), avoid.end(),
                           [&](Cell a) { return Manhattan(center, a) >= radius; });
    };
    // Zones whose raised cells (distance < radius) never touch.
    const int spacing = 2 * radius;

    std::vector<Hotzone> zones;
    for (int i = 0; i < count; ++i) {
        bool placed = false;
        for (int pass = 0; pass < 2 && !placed; ++pass) {
            const bool needSpacing = (pass == 0);
            for (int attempt = 0; attempt < kAttempts && !placed; ++attempt) {
                const Cell center{pickX(rng), pickY(rng)};
                if (!clearOfAvoid(center)) continue;
                const bool spaced = std::all_of(zones.begin(), zones.end(), [&](const Hotzone& z) {
                    return Manhattan(z.center, center) >= (needSpacing ? spacing : 1);
                });
                if (!spaced) continue;
                zones.push_back({center, peak});
                placed = true;
            }
        }
    }
    return zones;
}

}  // namespace snake
