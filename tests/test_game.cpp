#include <cstdlib>
#include <optional>
#include <vector>

#include "core/Game.h"
#include "testing/TestHarness.h"

using snake::Cell;
using snake::DeathCause;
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

// Test-only AI: keep going straight, else turn right, else turn left.
// On an open grid with a short snake this circles the border forever.
std::optional<Direction> WallFollower(const Game& g) {
    const Direction h = g.GetSnake().Heading();
    const Direction right = static_cast<Direction>((static_cast<int>(h) + 1) % 4);
    const Direction left = static_cast<Direction>((static_cast<int>(h) + 3) % 4);
    for (Direction d : {h, right, left})
        if (g.IsSafeMove(d)) return d;
    return std::nullopt;
}

// Advances `seconds` of gameplay in frames of `frame` seconds.
void Run(Game& g, double seconds, double frame) {
    const int frames = static_cast<int>(seconds / frame + 0.5);
    for (int i = 0; i < frames; ++i) g.Update(frame);
}

// Human-mode helper: steer greedily toward the regular fruit until one is eaten.
bool EatRegularFruit(Game& g) {
    const int start = g.Score();
    for (int i = 0; i < 500 && g.GetStatus() == Status::Playing && g.Score() == start; ++i) {
        Cell target{-1, -1};
        for (const Fruit& f : g.Fruits())
            if (f.kind == FruitKind::Regular) target = f.cell;
        const Cell head = g.GetSnake().Head();
        Direction best = g.GetSnake().Heading();
        int bestDist = 1 << 30;
        for (Direction d : snake::kAllDirections) {
            if (!g.IsSafeMove(d)) continue;
            const Cell n = snake::Step(head, d);
            const int dist = std::abs(n.x - target.x) + std::abs(n.y - target.y);
            if (dist < bestDist) {
                bestDist = dist;
                best = d;
            }
        }
        g.SetDirection(best);
        g.StepOnce();
    }
    return g.Score() == start + 1;
}

}  // namespace

// ---- Start state [PWR-1, BASE-1] ----

TEST(Game_StartsInHumanModePlayingWithOneFruit) {
    Game g(GameConfig{});
    CHECK(g.GetMode() == Mode::Human);
    CHECK(g.GetStatus() == Status::Playing);
    CHECK(g.Score() == 0);
    CHECK(g.GetSnake().Length() == 3);
    CHECK((g.GetSnake().Head() == Cell{8, 6}));
    CHECK(g.Fruits().size() == 1);
    CHECK(g.Fruits()[0].kind == FruitKind::Regular);
    CHECK(!g.GetSnake().Occupies(g.Fruits()[0].cell));
}

TEST(Game_EveryPresetBuildsMatchingGridAndHotzones) {
    for (const snake::GridPreset& p : snake::kGridPresets) {
        GameConfig c;
        c.width = p.width;
        c.height = p.height;
        c.hotzoneCount = p.hotzones;
        Game g(c);
        CHECK(g.GetGrid().Width() == p.width);
        CHECK(g.GetGrid().Height() == p.height);
        CHECK(static_cast<int>(g.Hotzones().size()) == p.hotzones);
        for (const Hotzone& z : g.Hotzones()) CHECK(g.GetGrid().Cost(z.center) == 5);
        for (const Cell& c2 : g.GetSnake().Body()) CHECK(g.GetGrid().Cost(c2) == 1);
    }
}

// ---- Fruit spawning [PWR-2] ----

TEST(Game_FruitOnlySpawnsOnFreeCells) {
    // 4x3 grid: after eating, only (0,0) and (3,2) are free.
    for (unsigned seed = 1; seed <= 40; ++seed) {
        GameConfig c = NoHotzones();
        c.width = 4;
        c.height = 3;
        c.seed = seed;
        c.powerUpEvery = 1;  // also spawn a power-up after this regular fruit
        Game g(c);
        const std::vector<Cell> body = {{1, 1}, {1, 0}, {2, 0}, {3, 0}, {3, 1},
                                        {2, 1}, {2, 2}, {1, 2}, {0, 2}};
        g.Load(GameSetup{Snake(body, Direction::Down), {Fruit{{0, 1}, FruitKind::Regular}}, {}});
        g.SetDirection(Direction::Left);
        g.StepOnce();
        CHECK(g.Score() == 1);
        CHECK(g.Fruits().size() == 2);
        bool regular = false, powerUp = false;
        for (const Fruit& f : g.Fruits()) {
            CHECK(((f.cell == Cell{0, 0}) || (f.cell == Cell{3, 2})));
            CHECK(!g.GetSnake().Occupies(f.cell));
            regular = regular || f.kind == FruitKind::Regular;
            powerUp = powerUp || f.kind == FruitKind::PowerUp;
        }
        CHECK(regular && powerUp);
        CHECK(g.Fruits()[0].cell != g.Fruits()[1].cell);
    }
}

TEST(Game_PowerUpAppearsAfterEveryThirdRegularFruit) {
    GameConfig c = NoHotzones();
    c.width = 32;
    c.height = 24;
    c.seed = 3;
    Game g(c);
    auto hasPowerUp = [&] {
        for (const Fruit& f : g.Fruits())
            if (f.kind == FruitKind::PowerUp) return true;
        return false;
    };
    CHECK(EatRegularFruit(g));
    CHECK(!hasPowerUp());
    CHECK(EatRegularFruit(g));
    CHECK(!hasPowerUp());
    CHECK(EatRegularFruit(g));
    CHECK(hasPowerUp());
}

// ---- Movement, growth, collisions [BASE-2..5] ----

TEST(Game_EatingRegularFruitGrowsAndScores) {
    Game g(NoHotzones());
    g.Load(GameSetup{Snake({5, 5}, Direction::Right, 3), {Fruit{{6, 5}, FruitKind::Regular}}, {}});
    g.StepOnce();
    CHECK(g.Score() == 1);
    CHECK(g.GetSnake().Length() == 4);
    CHECK((g.GetSnake().Head() == Cell{6, 5}));
    CHECK(g.GetMode() == Mode::Human);
}

TEST(Game_ReversalInputIsIgnored) {
    Game g(NoHotzones());
    g.Load(GameSetup{Snake({5, 5}, Direction::Right, 3), {}, {}});
    g.SetDirection(Direction::Left);
    g.StepOnce();
    CHECK((g.GetSnake().Head() == Cell{6, 5}));
    CHECK(g.GetStatus() == Status::Playing);
}

TEST(Game_LastAcceptedPressBeforeStepWins) {
    Game g(NoHotzones());
    g.Load(GameSetup{Snake({5, 5}, Direction::Right, 3), {}, {}});
    g.SetDirection(Direction::Up);
    g.SetDirection(Direction::Down);
    g.StepOnce();
    CHECK((g.GetSnake().Head() == Cell{5, 6}));
}

TEST(Game_HittingWallEndsGame) {
    Game g(NoHotzones());
    g.Load(GameSetup{Snake({15, 5}, Direction::Right, 3), {}, {}});
    g.StepOnce();
    CHECK(g.GetStatus() == Status::GameOver);
    CHECK(g.Cause() == DeathCause::Wall);
    const int steps = g.StepCount();
    g.StepOnce();
    g.Update(0.2);
    CHECK(g.StepCount() == steps);  // frozen after game over
}

TEST(Game_HittingBodyEndsGame) {
    // Head (5,5) moving up; body loops around to the right.
    const std::vector<Cell> body = {{5, 5}, {5, 6}, {6, 6}, {6, 5}, {6, 4}, {5, 4}};
    {
        Game g(NoHotzones());
        g.Load(GameSetup{Snake(body, Direction::Up), {}, {}});
        g.SetDirection(Direction::Right);  // into a middle body cell
        g.StepOnce();
        CHECK(g.GetStatus() == Status::GameOver);
        CHECK(g.Cause() == DeathCause::Body);
    }
    {
        Game g(NoHotzones());
        g.Load(GameSetup{Snake(body, Direction::Up), {}, {}});
        g.StepOnce();  // straight up into the tail (5,4)
        CHECK(g.GetStatus() == Status::GameOver);
        CHECK(g.Cause() == DeathCause::Body);
    }
}

TEST(Game_RestartResetsRound) {
    Game g(GameConfig{});
    g.Load(GameSetup{Snake({15, 5}, Direction::Right, 5), {}, {}});
    g.StepOnce();
    CHECK(g.GetStatus() == Status::GameOver);
    g.Restart();
    CHECK(g.GetStatus() == Status::Playing);
    CHECK(g.GetMode() == Mode::Human);
    CHECK(g.Score() == 0);
    CHECK(g.GetSnake().Length() == 3);
    CHECK(g.Fruits().size() == 1);
    CHECK(g.Hotzones().size() == 1);
}

TEST(Game_IsSafeMoveRejectsReverseWallAndBody) {
    Game g(NoHotzones());
    const std::vector<Cell> body = {{0, 1}, {1, 1}, {1, 0}, {2, 0}};  // head (0,1) moving left
    g.Load(GameSetup{Snake(body, Direction::Left), {}, {}});
    CHECK(!g.IsSafeMove(Direction::Right));  // reverse
    CHECK(!g.IsSafeMove(Direction::Left));   // wall
    CHECK(g.IsSafeMove(Direction::Up));      // (0,0) free
    CHECK(g.IsSafeMove(Direction::Down));    // (0,2) free
    CHECK(g.IsBlocked({1, 0}));
}

// ---- Timing [GRID-5, frame cap] ----

TEST(Game_StepRateIsEightPerSecondEvenInHotzones) {
    for (int withZone = 0; withZone <= 1; ++withZone) {
        Game g(NoHotzones());
        std::vector<Hotzone> zones;
        if (withZone) zones.push_back(Hotzone{{6, 5}, 5});  // snake drives through it
        g.Load(GameSetup{Snake({2, 5}, Direction::Right, 3), {}, zones});
        Run(g, 1.0, 0.05);
        CHECK(g.StepCount() == 8);
        CHECK(g.Score() == 0);
        CHECK(g.GetStatus() == Status::Playing);
    }
}

TEST(Game_LongFrameIsCapped) {
    Game g(NoHotzones());
    g.Load(GameSetup{Snake({2, 5}, Direction::Right, 3), {}, {}});
    g.Update(5.0);
    CHECK(g.StepCount() == 2);  // 0.25 s cap at 1/8 s per step
}

// ---- Power-up and AI mode [PWR-3..8] ----

TEST(Game_EatingPowerUpStartsAiForTenSeconds) {
    Game g(NoHotzones());
    g.Load(GameSetup{Snake({5, 5}, Direction::Right, 3), {Fruit{{6, 5}, FruitKind::PowerUp}}, {}});
    g.StepOnce();
    CHECK(g.GetMode() == Mode::AI);
    CHECK(g.PowerUpRemaining() == 10.0);
    CHECK(g.Score() == 1);
    CHECK(g.GetSnake().Length() == 4);
}

TEST(Game_AiLastsTenSecondsOfElapsedTimeAtAnyFrameRate) {
    for (double frame : {1.0 / 30.0, 1.0 / 60.0, 1.0 / 144.0, 0.1}) {
        Game g(NoHotzones());
        g.SetAiPolicy(WallFollower);
        g.Load(GameSetup{Snake({5, 5}, Direction::Right, 3), {}, {}});
        g.ActivatePowerUp();
        Run(g, 9.9, frame);
        CHECK(g.GetMode() == Mode::AI);
        CHECK(g.PowerUpRemaining() > 0.0 && g.PowerUpRemaining() < 0.15);
        Run(g, 0.2, frame);
        CHECK(g.GetMode() == Mode::Human);
        CHECK(g.PowerUpRemaining() == 0.0);
        CHECK(g.GetStatus() == Status::Playing);
    }
}

TEST(Game_AiKeepsStateWhenControlReturns) {
    Game g(NoHotzones());
    g.SetAiPolicy(WallFollower);
    g.Load(GameSetup{Snake({2, 5}, Direction::Right, 3), {Fruit{{3, 5}, FruitKind::PowerUp}}, {}});
    g.StepOnce();
    CHECK(g.GetMode() == Mode::AI);
    Run(g, 10.5, 1.0 / 60.0);
    CHECK(g.GetMode() == Mode::Human);
    CHECK(g.GetStatus() == Status::Playing);
    CHECK(g.Score() == 1);
    CHECK(g.GetSnake().Length() == 4);
    CHECK(g.StepCount() > 80);  // no restart: steps kept counting
    const Cell before = g.GetSnake().Head();
    g.StepOnce();  // the player now drives; heading is kept
    const Cell after = g.GetSnake().Head();
    CHECK(std::abs(after.x - before.x) + std::abs(after.y - before.y) == 1);
}

TEST(Game_PlayerInputIgnoredDuringAi) {
    Game g(NoHotzones());
    g.SetAiPolicy([](const Game&) { return std::optional<Direction>(Direction::Up); });
    g.Load(GameSetup{Snake({5, 5}, Direction::Right, 3), {}, {}});
    g.ActivatePowerUp();
    g.SetDirection(Direction::Down);
    g.StepOnce();
    CHECK((g.GetSnake().Head() == Cell{5, 4}));
}

TEST(Game_PowerUpDuringAiResetsCountdown) {
    Game g(NoHotzones());
    g.SetAiPolicy(WallFollower);  // drives straight right into the power-up first
    g.Load(GameSetup{Snake({2, 5}, Direction::Right, 3), {Fruit{{12, 5}, FruitKind::PowerUp}}, {}});
    g.ActivatePowerUp();
    double elapsed = 0.0;
    while (g.Score() == 0 && elapsed < 5.0) {
        g.Update(0.05);
        elapsed += 0.05;
    }
    CHECK(g.Score() == 1);
    CHECK(elapsed > 1.2);
    CHECK(g.PowerUpRemaining() > 9.9);
    Run(g, 10.0 - elapsed + 0.5, 0.05);  // past the original 10 s
    CHECK(g.GetMode() == Mode::AI);
}

TEST(Game_NoLegalAiMoveEndsGameNormally) {
    Game g(NoHotzones());
    g.SetAiPolicy([](const Game&) { return std::optional<Direction>(); });
    g.Load(GameSetup{Snake({15, 5}, Direction::Right, 3), {}, {}});
    g.ActivatePowerUp();
    g.StepOnce();
    CHECK(g.GetStatus() == Status::GameOver);
    CHECK(g.Cause() == DeathCause::Wall);
}

// Start wait (docs/DECISIONS.md): with waitForFirstMove the round holds still
// until the player's first accepted move key.
TEST(Game_NoStartWaitByDefault) {
    Game g(NoHotzones());
    CHECK(!g.IsWaitingForStart());
    g.Update(0.125);
    CHECK(g.StepCount() == 1);
}

TEST(Game_StartWaitHoldsUntilFirstMoveKey) {
    GameConfig config = NoHotzones();
    config.waitForFirstMove = true;
    Game g(config);
    const Cell start = g.GetSnake().Head();
    CHECK(g.IsWaitingForStart());
    for (int i = 0; i < 40; ++i) g.Update(0.25);  // 10 s pass, nothing moves
    CHECK(g.StepCount() == 0);
    CHECK((g.GetSnake().Head() == start));
    CHECK(g.GetStatus() == Status::Playing);

    g.SetDirection(Direction::Left);  // reversal: ignored, still waiting
    g.Update(0.25);
    CHECK(g.IsWaitingForStart());
    CHECK(g.StepCount() == 0);

    g.SetDirection(Direction::Up);  // accepted: the round starts
    CHECK(!g.IsWaitingForStart());
    g.Update(0.125);
    CHECK(g.StepCount() == 1);
    CHECK((g.GetSnake().Head() == Cell{start.x, start.y - 1}));
}

TEST(Game_StartWaitReturnsOnRestartAndLoad) {
    GameConfig config = NoHotzones();
    config.waitForFirstMove = true;
    Game g(config);
    g.SetDirection(Direction::Right);
    g.Update(0.125);
    CHECK(!g.IsWaitingForStart());
    g.Restart();
    CHECK(g.IsWaitingForStart());
    g.SetDirection(Direction::Down);
    g.Load(GameSetup{Snake({5, 5}, Direction::Right, 3), {}, {}});
    CHECK(g.IsWaitingForStart());
    g.Update(1.0);
    CHECK(g.StepCount() == 0);
}
