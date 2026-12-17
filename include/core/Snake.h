#pragma once

#include <deque>
#include <vector>

#include "core/Direction.h"
#include "core/Grid.h"

namespace snake {

// The snake's body as an ordered list of cells: front is the head, back is
// the tail. It knows how to move; the game rules decide whether a move is legal.
class Snake {
public:
    Snake() = default;

    // Head at `head`, body trailing behind it (opposite of `heading`).
    Snake(Cell head, Direction heading, int length);

    // Explicit body, head first. Used by tests and debug scenarios.
    Snake(const std::vector<Cell>& body, Direction heading);

    Cell Head() const { return body_.front(); }
    Cell Tail() const { return body_.back(); }
    Direction Heading() const { return heading_; }
    int Length() const { return static_cast<int>(body_.size()); }
    const std::deque<Cell>& Body() const { return body_; }

    bool Occupies(Cell cell) const;

    // Moves the head one cell in `direction`. The tail follows unless `grow`.
    void Advance(Direction direction, bool grow);

private:
    std::deque<Cell> body_;
    Direction heading_ = Direction::Right;
};

}  // namespace snake
