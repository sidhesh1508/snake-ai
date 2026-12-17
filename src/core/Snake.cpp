#include "core/Snake.h"

#include <algorithm>

namespace snake {

Snake::Snake(Cell head, Direction heading, int length) : heading_(heading) {
    const Direction back = Opposite(heading);
    Cell cell = head;
    for (int i = 0; i < std::max(1, length); ++i) {
        body_.push_back(cell);
        cell = Step(cell, back);
    }
}

Snake::Snake(const std::vector<Cell>& body, Direction heading)
    : body_(body.begin(), body.end()), heading_(heading) {
    if (body_.empty()) body_.push_back({0, 0});
}

bool Snake::Occupies(Cell cell) const {
    return std::find(body_.begin(), body_.end(), cell) != body_.end();
}

void Snake::Advance(Direction direction, bool grow) {
    body_.push_front(Step(Head(), direction));
    if (!grow) body_.pop_back();
    heading_ = direction;
}

}  // namespace snake
