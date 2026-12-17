#include "core/Grid.h"

#include <algorithm>

namespace snake {

Grid::Grid(int width, int height)
    : width_(std::max(1, width)),
      height_(std::max(1, height)),
      costs_(static_cast<std::size_t>(width_) * static_cast<std::size_t>(height_), kMinCost) {}

bool Grid::InBounds(Cell cell) const {
    return cell.x >= 0 && cell.y >= 0 && cell.x < width_ && cell.y < height_;
}

bool Grid::SetCost(Cell cell, int cost) {
    if (!InBounds(cell) || cost < kMinCost || cost > kMaxCost) {
        return false;
    }
    costs_[Index(cell)] = cost;
    return true;
}

void Grid::ResetCosts() {
    std::fill(costs_.begin(), costs_.end(), kMinCost);
}

}  // namespace snake
