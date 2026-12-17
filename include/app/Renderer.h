#pragma once

#include "core/AiPilot.h"
#include "core/Game.h"

namespace snake {

// What the renderer needs besides the game state.
struct ViewState {
    bool showRoute = true;      // route overlay on/off (V)
    int presetIndex = 0;        // which grid preset is active (keys 1/2/3)
    int replanCount = 0;        // AI plans made this round
    const char* scenario = nullptr;  // debug scenario name, if one is loaded
};

// Draws one frame from the game state. Reads only; never changes the game.
class Renderer {
public:
    static constexpr int kHudHeight = 64;
    static constexpr int kBoardWidth = 960;    // 4:3 like every grid preset
    static constexpr int kBoardHeight = 720;
    static constexpr int kPanelWidth = 300;
    static constexpr int kWindowWidth = kBoardWidth + kPanelWidth;
    static constexpr int kWindowHeight = kHudHeight + kBoardHeight;

    // `preview` is the plan the AI would make from the current state.
    void Draw(const Game& game, const AiPlan& preview, const ViewState& view) const;
};

}  // namespace snake
