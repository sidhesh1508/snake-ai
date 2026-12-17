#include "app/App.h"

#include <random>

#include "raylib.h"

namespace snake {

App::App() { NewGame(0); }

void App::NewGame(int presetIndex) {
    const GridPreset& preset = kGridPresets[static_cast<std::size_t>(presetIndex)];
    GameConfig config;
    config.width = preset.width;
    config.height = preset.height;
    config.hotzoneCount = preset.hotzones;
    config.seed = std::random_device{}();
    config.waitForFirstMove = true;  // the snake holds still until the first move key

    game_ = std::make_unique<Game>(config);
    // The AI replans from the current state immediately before every AI step.
    game_->SetAiPolicy([this](const Game& game) { return pilot_.NextMove(game); });
    pilot_.Reset();
    view_.presetIndex = presetIndex;
    view_.scenario = nullptr;
}

void App::RestartRound() {
    game_->Restart();
    pilot_.Reset();
    view_.scenario = nullptr;
}

void App::HandleInput() {
    // Movement. The game ignores these during AI mode and for reversals.
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) game_->SetDirection(Direction::Up);
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) game_->SetDirection(Direction::Down);
    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) game_->SetDirection(Direction::Left);
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) game_->SetDirection(Direction::Right);

    if (IsKeyPressed(KEY_R) && game_->GetStatus() == Status::GameOver) RestartRound();
    if (IsKeyPressed(KEY_ONE)) NewGame(0);
    if (IsKeyPressed(KEY_TWO)) NewGame(1);
    if (IsKeyPressed(KEY_THREE)) NewGame(2);
    if (IsKeyPressed(KEY_V)) view_.showRoute = !view_.showRoute;
}

void App::Run() {
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(Renderer::kWindowWidth, Renderer::kWindowHeight, "AI-Powered Snake");
    SetTargetFPS(60);
    while (!WindowShouldClose()) {
        HandleInput();
        game_->Update(GetFrameTime());  // elapsed time drives steps and the power-up timer

        // What the AI would do from here: the exact plan of its next step.
        AiPlan preview;
        if (game_->GetStatus() == Status::Playing) preview = PlanMove(*game_);
        view_.replanCount = pilot_.PlanCount();

        BeginDrawing();
        renderer_.Draw(*game_, preview, view_);
        EndDrawing();
    }
    CloseWindow();
}

}  // namespace snake
