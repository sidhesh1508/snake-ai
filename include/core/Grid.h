#pragma once

#include <vector>

namespace snake {

// A cell position on the grid. x grows to the right, y grows downward.
struct Cell {
    int x = 0;
    int y = 0;

    bool operator==(const Cell& other) const { return x == other.x && y == other.y; }
    bool operator!=(const Cell& other) const { return !(*this == other); }
};

// Rectangular grid that stores an integer traversal cost for every cell.
// Costs are game data: pathfinding reads them, rendering only displays them.
class Grid {
public:
    static constexpr int kMinCost = 1;  // normal cell
    static constexpr int kMaxCost = 5;  // hottest hotzone cell

    // Width and height below 1 are raised to 1. Every cell starts at kMinCost.
    Grid(int width, int height);

    int Width() const { return width_; }
    int Height() const { return height_; }
    int CellCount() const { return width_ * height_; }

    bool InBounds(Cell cell) const;

    // Row-major index of an in-bounds cell.
    int Index(Cell cell) const { return cell.y * width_ + cell.x; }

    // Cost of an in-bounds cell. Callers check InBounds first.
    int Cost(Cell cell) const { return costs_[Index(cell)]; }

    // Sets the cost if the cell is in bounds and cost is within
    // [kMinCost, kMaxCost]. Returns false and changes nothing otherwise.
    bool SetCost(Cell cell, int cost);

    // Sets every cell back to kMinCost.
    void ResetCosts();

private:
    int width_;
    int height_;
    std::vector<int> costs_;
};

}  // namespace snake
