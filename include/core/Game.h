#pragma once

#include <array>
#include <functional>
#include <optional>
#include <random>
#include <vector>

#include "core/Direction.h"
#include "core/Grid.h"
#include "core/Hotzone.h"
#include "core/Snake.h"

namespace snake {

enum class Mode { Human, AI };
enum class Status { Playing, GameOver };
enum class DeathCause { None, Wall, Body };
enum class FruitKind { Regular, PowerUp };

struct Fruit {
    Cell cell;
    FruitKind kind = FruitKind::Regular;
};

// Grid sizes the player picks with keys 1, 2, 3 (see docs/DECISIONS.md).
struct GridPreset {
    int width;
    int height;
    int hotzones;
};
inline constexpr std::array<GridPreset, 3> kGridPresets = {{{16, 12, 1}, {24, 18, 2}, {32, 24, 3}}};

struct GameConfig {
    int width = 16;
    int height = 12;
    int hotzoneCount = 1;
    int hotzonePeak = Grid::kMaxCost;
    int initialLength = 3;
    double stepSeconds = 1.0 / 8.0;   // one movement step every 1/8 s
    double powerUpSeconds = 10.0;     // AI control duration
    int powerUpEvery = 3;             // a power-up appears after every Nth regular fruit
    unsigned seed = 1;
    bool waitForFirstMove = false;    // a round holds still until the first accepted move key
};

// Everything needed to put the game in a chosen state (tests, debug scenarios).
struct GameSetup {
    Snake snake;
    std::vector<Fruit> fruits;
    std::vector<Hotzone> hotzones;
};

// Game state and rules. No rendering, no input devices, no raylib.
class Game {
public:
    // Chooses the direction for an AI-controlled step. Called once immediately
    // before every step in AI mode. Returning nullopt means "no legal move":
    // the snake keeps its heading and the normal collision rules apply.
    using AiPolicy = std::function<std::optional<Direction>(const Game&)>;

    explicit Game(const GameConfig& config);

    // New round with the same config: fresh snake, hotzones, fruit, score 0.
    void Restart();

    // Replaces the round's state with `setup`. Score, mode and timers reset.
    void Load(const GameSetup& setup);

    void SetAiPolicy(AiPolicy policy) { aiPolicy_ = std::move(policy); }

    // Player input. Ignored during AI mode, after game over, and when it would
    // reverse the snake onto its own neck. The last accepted press before a
    // step is used for that step. An accepted press also ends the start wait.
    void SetDirection(Direction direction);

    // Advances gameplay by `seconds` of elapsed time (capped at
    // kMaxFrameSeconds). Runs every movement step that falls due and counts
    // the power-up timer down, in time order. Does nothing while waiting for
    // the first move.
    void Update(double seconds);

    // Performs one movement step now, ignoring the step timer.
    void StepOnce();

    // Starts AI mode with the full power-up duration, or resets the countdown
    // if AI mode is already on. Called when a power-up is eaten.
    void ActivatePowerUp();

    // Queries
    const GameConfig& Config() const { return config_; }
    const Grid& GetGrid() const { return grid_; }
    const Snake& GetSnake() const { return snake_; }
    const std::vector<Fruit>& Fruits() const { return fruits_; }
    const std::vector<Hotzone>& Hotzones() const { return hotzones_; }
    Mode GetMode() const { return mode_; }
    Status GetStatus() const { return status_; }
    DeathCause Cause() const { return cause_; }
    int Score() const { return score_; }
    int StepCount() const { return steps_; }
    double PowerUpRemaining() const { return powerUpRemaining_; }
    // True from the start of a round (if config.waitForFirstMove) until the
    // player's first accepted move key.
    bool IsWaitingForStart() const { return waiting_; }

    // True if entering `cell` ends the game: off the grid or on the body.
    bool IsBlocked(Cell cell) const;

    // True if `direction` is not a reversal and its target cell is not blocked.
    bool IsSafeMove(Direction direction) const;

    static constexpr double kMaxFrameSeconds = 0.25;

private:
    void ResetRoundState();
    void SpawnFruit(FruitKind kind);
    bool HasFruit(FruitKind kind) const;
    void EndGame(DeathCause cause);

    GameConfig config_;
    std::mt19937 rng_;
    Grid grid_;
    Snake snake_;
    std::vector<Fruit> fruits_;
    std::vector<Hotzone> hotzones_;
    AiPolicy aiPolicy_;

    Mode mode_ = Mode::Human;
    Status status_ = Status::Playing;
    DeathCause cause_ = DeathCause::None;
    Direction pending_ = Direction::Right;
    int score_ = 0;
    int regularEaten_ = 0;
    int steps_ = 0;
    double stepAccumulator_ = 0.0;
    double powerUpRemaining_ = 0.0;
    bool waiting_ = false;
};

}  // namespace snake
