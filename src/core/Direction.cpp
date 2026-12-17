#include "core/Direction.h"

namespace snake {

Direction Opposite(Direction direction) {
    switch (direction) {
        case Direction::Up: return Direction::Down;
        case Direction::Right: return Direction::Left;
        case Direction::Down: return Direction::Up;
        case Direction::Left: return Direction::Right;
    }
    return direction;
}

Cell Step(Cell cell, Direction direction) {
    switch (direction) {
        case Direction::Up: return {cell.x, cell.y - 1};
        case Direction::Right: return {cell.x + 1, cell.y};
        case Direction::Down: return {cell.x, cell.y + 1};
        case Direction::Left: return {cell.x - 1, cell.y};
    }
    return cell;
}

const char* ToString(Direction direction) {
    switch (direction) {
        case Direction::Up: return "Up";
        case Direction::Right: return "Right";
        case Direction::Down: return "Down";
        case Direction::Left: return "Left";
    }
    return "?";
}

}  // namespace snake
