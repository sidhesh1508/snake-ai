#include "core/Game.h"

#include <algorithm>

namespace snake {

namespace {
// Tolerance for comparing accumulated floating-point time.
constexpr double kTimeEpsilon = 1e-9;
}  // namespace

Game::Game(const GameConfig& config)
    : config_(config), rng_(config.seed), grid_(config.width, config.height) {
    config_.width = grid_.Width();
    config_.height = grid_.Height();
    config_.stepSeconds = std::max(0.01, config_.stepSeconds);
    config_.powerUpEvery = std::max(1, config_.powerUpEvery);
    Restart();
}

void Game::Restart() {
    // Fit the starting snake on the grid: it trails left from the center.
    const Cell head{grid_.Width() / 2, grid_.Height() / 2};
    const int length = std::clamp(config_.initialLength, 1, head.x + 1);
    snake_ = Snake(head, Direction::Right, length);

    const std::vector<Cell> body(snake_.Body().begin(), snake_.Body().end());
    hotzones_ = PlaceHotzones(grid_, config_.hotzoneCount, config_.hotzonePeak, rng_, body);
    BuildCostMap(grid_, hotzones_);

    fruits_.clear();
    ResetRoundState();
    SpawnFruit(FruitKind::Regular);
}

void Game::Load(const GameSetup& setup) {
    snake_ = setup.snake;
    hotzones_ = setup.hotzones;
    BuildCostMap(grid_, hotzones_);
    fruits_.clear();
    for (const Fruit& fruit : setup.fruits) {
        if (grid_.InBounds(fruit.cell) && !snake_.Occupies(fruit.cell)) fruits_.push_back(fruit);
    }
    ResetRoundState();
}

void Game::ResetRoundState() {
    mode_ = Mode::Human;
    status_ = Status::Playing;
    cause_ = DeathCause::None;
    pending_ = snake_.Heading();
    score_ = 0;
    regularEaten_ = 0;
    steps_ = 0;
    stepAccumulator_ = 0.0;
    powerUpRemaining_ = 0.0;
    waiting_ = config_.waitForFirstMove;
}

void Game::SetDirection(Direction direction) {
    if (status_ != Status::Playing || mode_ == Mode::AI) return;
    if (snake_.Length() > 1 && direction == Opposite(snake_.Heading())) return;
    pending_ = direction;
    waiting_ = false;
}

void Game::ActivatePowerUp() {
    mode_ = Mode::AI;
    powerUpRemaining_ = config_.powerUpSeconds;
}

void Game::Update(double seconds) {
    if (waiting_) return;
    double remaining = std::min(seconds, kMaxFrameSeconds);
    while (remaining > kTimeEpsilon && status_ == Status::Playing) {
        // Advance to the next event: a step falling due, the power-up
        // expiring, or the end of this frame, whichever comes first.
        double chunk = std::min(remaining, config_.stepSeconds - stepAccumulator_);
        if (mode_ == Mode::AI) chunk = std::min(chunk, powerUpRemaining_);
        chunk = std::max(chunk, 0.0);

        remaining -= chunk;
        stepAccumulator_ += chunk;
        if (mode_ == Mode::AI) {
            powerUpRemaining_ -= chunk;
            if (powerUpRemaining_ <= kTimeEpsilon) {
                powerUpRemaining_ = 0.0;
                mode_ = Mode::Human;
                pending_ = snake_.Heading();  // keep going straight until the player turns
            }
        }
        if (stepAccumulator_ >= config_.stepSeconds - kTimeEpsilon) {
            stepAccumulator_ = 0.0;
            StepOnce();
        }
    }
}

void Game::StepOnce() {
    if (status_ != Status::Playing) return;

    Direction direction = pending_;
    if (mode_ == Mode::AI) {
        direction = snake_.Heading();
        if (aiPolicy_) {
            if (const std::optional<Direction> choice = aiPolicy_(*this)) direction = *choice;
        }
    }
    // Reversing onto the neck is never a legal move.
    if (snake_.Length() > 1 && direction == Opposite(snake_.Heading())) direction = snake_.Heading();

    const Cell next = Step(snake_.Head(), direction);
    if (!grid_.InBounds(next)) {
        EndGame(DeathCause::Wall);
        return;
    }
    if (snake_.Occupies(next)) {
        EndGame(DeathCause::Body);
        return;
    }

    const auto eaten = std::find_if(fruits_.begin(), fruits_.end(),
                                    [&](const Fruit& f) { return f.cell == next; });
    const bool grow = eaten != fruits_.end();
    snake_.Advance(direction, grow);
    ++steps_;
    if (!grow) return;

    const FruitKind kind = eaten->kind;
    fruits_.erase(eaten);
    ++score_;
    if (kind == FruitKind::Regular) {
        ++regularEaten_;
        SpawnFruit(FruitKind::Regular);
        if (regularEaten_ % config_.powerUpEvery == 0 && !HasFruit(FruitKind::PowerUp)) {
            SpawnFruit(FruitKind::PowerUp);
        }
    } else {
        ActivatePowerUp();  // starts AI mode, or resets the countdown if already active
    }
}

bool Game::IsBlocked(Cell cell) const { return !grid_.InBounds(cell) || snake_.Occupies(cell); }

bool Game::IsSafeMove(Direction direction) const {
    if (snake_.Length() > 1 && direction == Opposite(snake_.Heading())) return false;
    return !IsBlocked(Step(snake_.Head(), direction));
}

void Game::SpawnFruit(FruitKind kind) {
    std::vector<Cell> free;
    free.reserve(static_cast<std::size_t>(grid_.CellCount()));
    for (int y = 0; y < grid_.Height(); ++y) {
        for (int x = 0; x < grid_.Width(); ++x) {
            const Cell cell{x, y};
            const bool hasFruit = std::any_of(fruits_.begin(), fruits_.end(),
                                              [&](const Fruit& f) { return f.cell == cell; });
            if (!snake_.Occupies(cell) && !hasFruit) free.push_back(cell);
        }
    }
    if (free.empty()) return;  // board full: nothing to spawn
    std::uniform_int_distribution<std::size_t> pick(0, free.size() - 1);
    fruits_.push_back({free[pick(rng_)], kind});
}

bool Game::HasFruit(FruitKind kind) const {
    return std::any_of(fruits_.begin(), fruits_.end(), [&](const Fruit& f) { return f.kind == kind; });
}

void Game::EndGame(DeathCause cause) {
    status_ = Status::GameOver;
    cause_ = cause;
}

}  // namespace snake
