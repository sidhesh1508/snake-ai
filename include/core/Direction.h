#pragma once

#include <array>

#include "core/Grid.h"

namespace snake {

// The four orthogonal moves. No diagonals exist in this game.
enum class Direction { Up, Right, Down, Left };

// Fixed order used wherever directions are tried one by one (ties included).
inline constexpr std::array<Direction, 4> kAllDirections = {
    Direction::Up, Direction::Right, Direction::Down, Direction::Left};

Direction Opposite(Direction direction);

// The neighbouring cell one move away. May be out of bounds.
Cell Step(Cell cell, Direction direction);

const char* ToString(Direction direction);

}  // namespace snake
