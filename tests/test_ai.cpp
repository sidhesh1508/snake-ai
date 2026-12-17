#include <algorithm>
#include <optional>
#include <vector>

#include "core/AiPilot.h"
#include "core/Game.h"
#include "testing/TestHarness.h"

using snake::AiPilot;
using snake::AiPlan;
using snake::Cell;
using snake::Direction;
using snake::Fruit;
using snake::FruitKind;
using snake::Game;
using snake::GameConfig;
using snake::GameSetup;
using snake::Hotzone;
using snake::Mode;
using snake::Snake;
using snake::Status;

namespace {

GameConfig NoHotzones() {
    GameConfig c;
    c.hotzoneCount = 0;
    return c;
}

void Run(Game& g, double seconds, double frame) {
    const int frames = static_cast<int>(seconds / frame + 0.5);
    for (int i = 0; i < frames; ++i) g.Update(frame);
}

bool AnySafeMove(const Game& g) {
    for (Direction d : snake::kAllDirections)
        if (g.IsSafeMove(d)) return true;
    return false;
}

}  // namespace

TEST(Ai_FirstMoveFollowsCheapestRouteAroundHotzone) {
    Game g(NoHotzones());
    g.Load(GameSetup{Snake({2, 6}, Direction::Right, 3), {Fruit{{12, 6}, FruitKind::Regular}},
                     {Hotzone{{7, 6}, 5}}});
    const AiPlan plan = snake::PlanMove(g);
    CHECK(plan.route.found);
    CHECK(!plan.usedFallback);
    CHECK((plan.route.cells.back() == Cell{12, 6}));
    CHECK(plan.fewestSteps.totalCost == 26);
    CHECK(plan.route.totalCost < plan.fewestSteps.totalCost);
    CHECK(plan.route.Steps() > plan.fewestSteps.Steps());
    CHECK(plan.move.has_value());
    CHECK((snake::Step(g.GetSnake().Head(), *plan.move) == plan.route.cells.front()));
    CHECK(std::find(plan.route.cells.begin(), plan.route.cells.end(), Cell{7, 6}) ==
          plan.route.cells.end());
}

TEST(Ai_TargetsCheapestFruitNotNearest) {
    // Near fruit (3 moves) sits in a hotzone center; far fruit (5 moves) is on cost-1 cells.
    Game g(NoHotzones());
    g.Load(GameSetup{Snake({5, 6}, Direction::Right, 3),
                     {Fruit{{8, 6}, FruitKind::Regular}, Fruit{{5, 1}, FruitKind::PowerUp}},
                     {Hotzone{{8, 6}, 5}}});
    const AiPlan plan = snake::PlanMove(g);
    CHECK((plan.route.cells.back() == Cell{5, 1}));
    CHECK(plan.route.totalCost == 5);
    CHECK(plan.move == Direction::Up);
}

TEST(Ai_RouteNeverEntersBodyIncludingTail) {
    // L-shaped snake: head (2,5) moving left, body runs right to x=4 then up to
    // the tail at (4,1). The fruit (6,3) is behind that wall: cutting through
    // (4,3) would take 4 moves, the legal way round the bottom takes 8.
    Game g(NoHotzones());
    const std::vector<Cell> body = {{2, 5}, {3, 5}, {4, 5}, {4, 4}, {4, 3}, {4, 2}, {4, 1}};
    g.Load(GameSetup{Snake(body, Direction::Left), {Fruit{{6, 3}, FruitKind::Regular}}, {}});
    const AiPlan plan = snake::PlanMove(g);
    CHECK(plan.route.found);
    CHECK(plan.route.Steps() == 8);
    for (const Cell& c : plan.route.cells) CHECK(!g.GetSnake().Occupies(c));
    CHECK(plan.move == Direction::Down);
}

TEST(Ai_ReplansBeforeEveryAiStep) {
    Game g(GameConfig{});
    AiPilot pilot;
    g.SetAiPolicy([&pilot](const Game& game) { return pilot.NextMove(game); });
    g.ActivatePowerUp();
    Run(g, 5.0, 1.0 / 60.0);
    CHECK(g.GetStatus() == Status::Playing);
    CHECK(g.StepCount() == 40);
    CHECK(pilot.PlanCount() == g.StepCount());
}

TEST(Ai_DoesNotPlanInHumanMode) {
    Game g(GameConfig{});
    AiPilot pilot;
    g.SetAiPolicy([&pilot](const Game& game) { return pilot.NextMove(game); });
    Run(g, 0.5, 1.0 / 60.0);
    CHECK(g.StepCount() == 4);
    CHECK(pilot.PlanCount() == 0);
}

TEST(Ai_CollectsSeveralFruitsDuringOnePowerUp) {
    int total = 0;
    for (unsigned seed = 1; seed <= 10; ++seed) {
        GameConfig c;
        c.seed = seed;
        Game g(c);
        AiPilot pilot;
        g.SetAiPolicy([&pilot](const Game& game) { return pilot.NextMove(game); });
        g.ActivatePowerUp();
        Run(g, 10.0, 1.0 / 60.0);
        CHECK(g.Score() >= 2);
        total += g.Score();
    }
    CHECK(total >= 30);
}

TEST(Ai_UnreachableFruitTakesSafeFallbackMove) {
    // Fruit in the corner (0,0) is sealed off by body cells (1,0) and (0,1).
    Game g(NoHotzones());
    const std::vector<Cell> body = {{2, 2}, {2, 1}, {2, 0}, {1, 0}, {1, 1}, {0, 1}};
    g.Load(GameSetup{Snake(body, Direction::Down), {Fruit{{0, 0}, FruitKind::Regular}}, {}});
    const AiPlan plan = snake::PlanMove(g);
    CHECK(!plan.route.found);
    CHECK(plan.usedFallback);
    CHECK(plan.move.has_value());
    CHECK(plan.move && g.IsSafeMove(*plan.move));

    AiPilot pilot;
    g.SetAiPolicy([&pilot](const Game& game) { return pilot.NextMove(game); });
    g.ActivatePowerUp();
    g.StepOnce();
    CHECK(g.GetStatus() == Status::Playing);
}

TEST(Ai_FallbackPrefersMoreSpaceOverLowerCost) {
    // Head (1,0) moving up. Left (0,0) is a dead end costing 2;
    // right (2,0) is open but costs 4. Space wins.
    Game g(NoHotzones());
    const std::vector<Cell> body = {{1, 0}, {1, 1}, {0, 1}};
    g.Load(GameSetup{Snake(body, Direction::Up), {}, {Hotzone{{3, 0}, 5}}});
    CHECK(g.GetGrid().Cost({0, 0}) == 2);
    CHECK(g.GetGrid().Cost({2, 0}) == 4);
    const AiPlan plan = snake::PlanMove(g);
    CHECK(plan.usedFallback);
    CHECK(plan.move == Direction::Right);
}

TEST(Ai_NoSafeMoveGivesNoMoveAndNormalGameOver) {
    // Head in the corner (0,0) moving left, boxed in by walls and its own body.
    Game g(NoHotzones());
    const std::vector<Cell> body = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
    g.Load(GameSetup{Snake(body, Direction::Left), {Fruit{{5, 5}, FruitKind::Regular}}, {}});
    const AiPlan plan = snake::PlanMove(g);
    CHECK(!plan.move.has_value());
    AiPilot pilot;
    g.SetAiPolicy([&pilot](const Game& game) { return pilot.NextMove(game); });
    g.ActivatePowerUp();
    g.StepOnce();
    CHECK(g.GetStatus() == Status::GameOver);
}

TEST(Ai_LongPlayNeverChoosesUnsafeMoveOrBlockedRoute) {
    int unsafeMoves = 0, missedSafeMoves = 0, badRoutes = 0, deathsWithSafeMove = 0;
    int stepsChecked = 0, fruitsEaten = 0;
    for (unsigned seed = 1; seed <= 12; ++seed) {
        for (const snake::GridPreset& p : snake::kGridPresets) {
            GameConfig c;
            c.width = p.width;
            c.height = p.height;
            c.hotzoneCount = p.hotzones;
            c.seed = seed;
            Game g(c);
            for (int step = 0; step < 600; ++step) {
                if (g.GetStatus() == Status::GameOver) {
                    fruitsEaten += g.Score();
                    g.Restart();
                }
                const AiPlan plan = snake::PlanMove(g);
                const bool anySafe = AnySafeMove(g);
                if (plan.move && !g.IsSafeMove(*plan.move)) ++unsafeMoves;
                if (!plan.move && anySafe) ++missedSafeMoves;
                for (const Cell& cell : plan.route.cells)
                    if (g.GetSnake().Occupies(cell)) ++badRoutes;
                if (plan.route.found &&
                    snake::RouteCost(g.GetGrid(), plan.route.cells) != plan.route.totalCost)
                    ++badRoutes;

                g.SetAiPolicy([&plan](const Game&) { return plan.move; });
                g.ActivatePowerUp();  // keep the AI in control for the whole run
                g.StepOnce();
                if (g.GetStatus() == Status::GameOver && anySafe) ++deathsWithSafeMove;
                ++stepsChecked;
            }
            fruitsEaten += g.Score();
        }
    }
    CHECK(stepsChecked == 12 * 3 * 600);
    CHECK(unsafeMoves == 0);
    CHECK(missedSafeMoves == 0);
    CHECK(badRoutes == 0);
    CHECK(deathsWithSafeMove == 0);
    CHECK(fruitsEaten > 500);
}
