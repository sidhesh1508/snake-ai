#pragma once

#include <random>
#include <vector>

#include "core/Grid.h"

namespace snake {

// A diamond-shaped region of expensive cells. The center costs `peak` and the
// cost drops by 1 per orthogonal step (Manhattan distance) until it reaches 1.
struct Hotzone {
    Cell center;
    int peak = Grid::kMaxCost;
};

// Cost this hotzone gives `cell`: max(1, peak - Manhattan distance).
int HotzoneCostAt(const Hotzone& zone, Cell cell);

// Raises cells inside the zone to the zone's cost. Where zones overlap the
// higher cost wins, so every gradient still steps by 1 toward its center.
void ApplyHotzone(Grid& grid, const Hotzone& zone);

// Resets all costs to 1, then applies every zone.
void BuildCostMap(Grid& grid, const std::vector<Hotzone>& zones);

// Picks up to `count` random zone centers. Every cell in `avoid` keeps cost 1.
// Centers stay far enough from the edge to fit the whole diamond when the grid
// allows it, and are spaced so zones do not overlap when there is room.
std::vector<Hotzone> PlaceHotzones(const Grid& grid, int count, int peak, std::mt19937& rng,
                                   const std::vector<Cell>& avoid);

}  // namespace snake
