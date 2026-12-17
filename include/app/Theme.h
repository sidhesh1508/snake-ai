#pragma once

#include "raylib.h"

namespace snake::theme {

// Board and UI
inline constexpr Color kBackground{22, 24, 30, 255};
inline constexpr Color kPanel{30, 33, 41, 255};
inline constexpr Color kGridLine{255, 255, 255, 18};
inline constexpr Color kText{230, 232, 238, 255};
inline constexpr Color kTextDim{150, 156, 170, 255};
inline constexpr Color kHeading{255, 196, 92, 255};

// Traversal cost 1..5: dark neutral, then darker-to-brighter orange heat.
inline constexpr Color kCostColors[5] = {
    {38, 42, 52, 255},    // 1 normal
    {84, 62, 42, 255},    // 2 low
    {138, 78, 38, 255},   // 3 moderate
    {192, 88, 32, 255},   // 4 high
    {240, 96, 28, 255},   // 5 hottest
};
inline constexpr const char* kCostNames[5] = {"Normal", "Low", "Moderate", "High", "Hottest"};

inline Color CostColor(int cost) {
    if (cost < 1) cost = 1;
    if (cost > 5) cost = 5;
    return kCostColors[cost - 1];
}

// Snake: green under the player, cyan under the AI.
inline constexpr Color kHumanBody{72, 190, 110, 255};
inline constexpr Color kHumanHead{150, 240, 170, 255};
inline constexpr Color kAiBody{56, 170, 230, 255};
inline constexpr Color kAiHead{150, 225, 255, 255};
inline constexpr Color kEye{16, 18, 24, 255};

// Fruit
inline constexpr Color kFruit{255, 72, 150, 255};      // regular: pink circle
inline constexpr Color kPowerUp{0, 225, 255, 255};     // power-up: cyan diamond
inline constexpr Color kOutline{255, 255, 255, 230};

// Route overlay
inline constexpr Color kRoute{0, 230, 255, 200};
inline constexpr Color kCompareRoute{255, 255, 255, 140};

}  // namespace snake::theme
