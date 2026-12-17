#include "core/Direction.h"
#include "core/Snake.h"
#include "testing/TestHarness.h"

using snake::Cell;
using snake::Direction;
using snake::Snake;

TEST(Direction_OppositePairs) {
    CHECK(snake::Opposite(Direction::Up) == Direction::Down);
    CHECK(snake::Opposite(Direction::Down) == Direction::Up);
    CHECK(snake::Opposite(Direction::Left) == Direction::Right);
    CHECK(snake::Opposite(Direction::Right) == Direction::Left);
}

TEST(Direction_StepMovesOneOrthogonalCell) {
    const Cell c{5, 5};
    CHECK((snake::Step(c, Direction::Up) == Cell{5, 4}));
    CHECK((snake::Step(c, Direction::Down) == Cell{5, 6}));
    CHECK((snake::Step(c, Direction::Left) == Cell{4, 5}));
    CHECK((snake::Step(c, Direction::Right) == Cell{6, 5}));
}

TEST(Snake_ConstructorTrailsBehindHead) {
    Snake s({5, 5}, Direction::Right, 3);
    CHECK(s.Length() == 3);
    CHECK((s.Head() == Cell{5, 5}));
    CHECK((s.Body()[1] == Cell{4, 5}));
    CHECK((s.Tail() == Cell{3, 5}));
    CHECK(s.Heading() == Direction::Right);
}

TEST(Snake_AdvanceWithoutGrowKeepsLength) {
    Snake s({5, 5}, Direction::Right, 3);
    s.Advance(Direction::Up, false);
    CHECK(s.Length() == 3);
    CHECK((s.Head() == Cell{5, 4}));
    CHECK((s.Tail() == Cell{4, 5}));
    CHECK(s.Heading() == Direction::Up);
}

TEST(Snake_AdvanceWithGrowAddsOneCell) {
    Snake s({5, 5}, Direction::Right, 3);
    s.Advance(Direction::Right, true);
    CHECK(s.Length() == 4);
    CHECK((s.Head() == Cell{6, 5}));
    CHECK((s.Tail() == Cell{3, 5}));
}

TEST(Snake_OccupiesWholeBodyIncludingTail) {
    Snake s({5, 5}, Direction::Right, 3);
    CHECK(s.Occupies({5, 5}));
    CHECK(s.Occupies({3, 5}));
    CHECK(!s.Occupies({6, 5}));
}
