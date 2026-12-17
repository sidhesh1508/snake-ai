#pragma once

#include <memory>

#include "app/Renderer.h"
#include "core/AiPilot.h"
#include "core/Game.h"

namespace snake {

// Owns the window and runs the frame loop: input, update, draw.
class App {
public:
    App();
    App(const App&) = delete;             // the AI policy captures `this`
    App& operator=(const App&) = delete;

    void Run();

private:
    // Starts a new game on grid preset `presetIndex` (0..2) with a fresh seed.
    void NewGame(int presetIndex);
    void RestartRound();
    void HandleInput();

    std::unique_ptr<Game> game_;
    AiPilot pilot_;
    Renderer renderer_;
    ViewState view_;
};

}  // namespace snake
