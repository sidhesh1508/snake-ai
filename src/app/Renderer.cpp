#include "app/Renderer.h"

#include <algorithm>
#include <cmath>

#include "app/Theme.h"
#include "raylib.h"

namespace snake {

namespace {

// Pixel placement of the grid inside the board area.
struct BoardGeometry {
    int cell;
    int originX;
    int originY;

    Rectangle CellRect(Cell c) const {
        return {static_cast<float>(originX + c.x * cell), static_cast<float>(originY + c.y * cell),
                static_cast<float>(cell), static_cast<float>(cell)};
    }
    Vector2 CellCenter(Cell c) const {
        return {originX + (c.x + 0.5f) * cell, originY + (c.y + 0.5f) * cell};
    }
};

BoardGeometry MakeGeometry(const Grid& grid) {
    const int cell = std::min(Renderer::kBoardWidth / grid.Width(), Renderer::kBoardHeight / grid.Height());
    const int originX = (Renderer::kBoardWidth - cell * grid.Width()) / 2;
    const int originY = Renderer::kHudHeight + (Renderer::kBoardHeight - cell * grid.Height()) / 2;
    return {cell, originX, originY};
}

void DrawTextCentered(const char* text, int centerX, int y, int size, Color color) {
    DrawText(text, centerX - MeasureText(text, size) / 2, y, size, color);
}

// ---- Board ----

void DrawBoard(const Grid& grid, const BoardGeometry& geo) {
    const int numberSize = std::max(10, geo.cell / 3);
    for (int y = 0; y < grid.Height(); ++y) {
        for (int x = 0; x < grid.Width(); ++x) {
            const Cell c{x, y};
            const Rectangle r = geo.CellRect(c);
            const int cost = grid.Cost(c);
            DrawRectangleRec(r, theme::CostColor(cost));
            DrawRectangleLinesEx(r, 1.0f, theme::kGridLine);
            if (cost > Grid::kMinCost) {
                const char* label = TextFormat("%d", cost);
                const int w = MeasureText(label, numberSize);
                DrawText(label, static_cast<int>(r.x + (r.width - w) / 2),
                         static_cast<int>(r.y + (r.height - numberSize) / 2), numberSize,
                         Fade(WHITE, 0.55f));
            }
        }
    }
}

// ---- Route overlay ----

void DrawRoute(const Game& game, const AiPlan& plan, const BoardGeometry& geo) {
    if (!plan.route.found) return;
    const float cell = static_cast<float>(geo.cell);

    // Fewest-moves route to the same fruit, as dots, when it differs.
    if (plan.fewestSteps.found && plan.fewestSteps.cells != plan.route.cells) {
        for (const Cell& c : plan.fewestSteps.cells)
            DrawCircleV(geo.CellCenter(c), cell * 0.09f, theme::kCompareRoute);
    }

    // Cheapest route as a thick line from the head to the target.
    Vector2 prev = geo.CellCenter(game.GetSnake().Head());
    for (const Cell& c : plan.route.cells) {
        const Vector2 next = geo.CellCenter(c);
        DrawLineEx(prev, next, cell * 0.16f, theme::kRoute);
        DrawCircleV(next, cell * 0.08f, theme::kRoute);
        prev = next;
    }
    const Vector2 target = geo.CellCenter(plan.route.cells.back());
    DrawRing(target, cell * 0.42f, cell * 0.48f, 0.0f, 360.0f, 32, theme::kRoute);
}

// ---- Items ----

void DrawFruitShape(FruitKind kind, Vector2 center, float cell, double time) {
    if (kind == FruitKind::Regular) {
        DrawCircleV(center, cell * 0.32f, theme::kOutline);
        DrawCircleV(center, cell * 0.27f, theme::kFruit);
        return;
    }
    // Power-up: cyan diamond with a pulsing ring and "AI" on it.
    const float pulse = 0.5f + 0.5f * static_cast<float>(std::sin(time * 6.0));
    DrawRing(center, cell * (0.40f + 0.06f * pulse), cell * (0.45f + 0.06f * pulse), 0.0f, 360.0f, 32,
             Fade(theme::kPowerUp, 0.35f + 0.4f * pulse));
    DrawPoly(center, 4, cell * 0.40f, 0.0f, theme::kOutline);
    DrawPoly(center, 4, cell * 0.34f, 0.0f, theme::kPowerUp);
    const int size = std::max(10, static_cast<int>(cell * 0.26f));
    DrawText("AI", static_cast<int>(center.x) - MeasureText("AI", size) / 2,
             static_cast<int>(center.y) - size / 2, size, theme::kEye);
}

void DrawFruits(const Game& game, const BoardGeometry& geo) {
    for (const Fruit& f : game.Fruits())
        DrawFruitShape(f.kind, geo.CellCenter(f.cell), static_cast<float>(geo.cell), GetTime());
}

void DrawSnake(const Game& game, const BoardGeometry& geo) {
    const bool ai = game.GetMode() == Mode::AI;
    const Color body = ai ? theme::kAiBody : theme::kHumanBody;
    const Color headColor = ai ? theme::kAiHead : theme::kHumanHead;
    const float inset = std::max(2.0f, geo.cell * 0.08f);
    const auto& cells = game.GetSnake().Body();

    for (std::size_t i = cells.size(); i-- > 0;) {
        Rectangle r = geo.CellRect(cells[i]);
        r.x += inset;
        r.y += inset;
        r.width -= 2 * inset;
        r.height -= 2 * inset;
        DrawRectangleRounded(r, 0.35f, 6, i == 0 ? headColor : body);
    }

    // Eyes look the way the snake is heading.
    const Vector2 c = geo.CellCenter(game.GetSnake().Head());
    const Cell ahead = Step({0, 0}, game.GetSnake().Heading());
    const float fx = static_cast<float>(ahead.x), fy = static_cast<float>(ahead.y);
    const float forward = geo.cell * 0.16f, side = geo.cell * 0.17f, radius = std::max(2.0f, geo.cell * 0.07f);
    DrawCircleV({c.x + fx * forward - fy * side, c.y + fy * forward + fx * side}, radius, theme::kEye);
    DrawCircleV({c.x + fx * forward + fy * side, c.y + fy * forward - fx * side}, radius, theme::kEye);
}

void DrawGameOver(const Game& game) {
    DrawRectangle(0, Renderer::kHudHeight, Renderer::kBoardWidth, Renderer::kBoardHeight, Fade(BLACK, 0.6f));
    const int cx = Renderer::kBoardWidth / 2;
    const int cy = Renderer::kHudHeight + Renderer::kBoardHeight / 2;
    const char* cause = game.Cause() == DeathCause::Wall ? "The snake hit the wall" : "The snake hit its body";
    DrawTextCentered("GAME OVER", cx, cy - 80, 56, theme::kText);
    DrawTextCentered(cause, cx, cy - 10, 24, theme::kTextDim);
    DrawTextCentered(TextFormat("Score: %d", game.Score()), cx, cy + 24, 28, theme::kHeading);
    DrawTextCentered("Press R to restart", cx, cy + 70, 24, theme::kText);
}

// Banner near the bottom of the board, so the snake and route stay visible.
void DrawStartPrompt() {
    const int cx = Renderer::kBoardWidth / 2;
    const Rectangle box{cx - 260.0f, Renderer::kHudHeight + Renderer::kBoardHeight - 84.0f, 520.0f, 56.0f};
    DrawRectangleRounded(box, 0.3f, 6, Fade(BLACK, 0.7f));
    DrawTextCentered("Press an arrow key or WASD to start", cx, static_cast<int>(box.y + 16), 24, theme::kText);
}

// ---- HUD and side panel ----

void DrawHud(const Game& game, const ViewState& view) {
    DrawRectangle(0, 0, Renderer::kWindowWidth, Renderer::kHudHeight, theme::kPanel);
    DrawText(TextFormat("Score  %d", game.Score()), 20, 18, 28, theme::kText);

    const bool ai = game.GetMode() == Mode::AI;
    const Rectangle badge{300, 12, 360, 40};
    DrawRectangleRounded(badge, 0.3f, 6, ai ? theme::kAiBody : theme::kHumanBody);
    if (ai) {
        // Countdown: text plus a bar that empties over the power-up duration.
        const double remaining = game.PowerUpRemaining();
        const float fraction = static_cast<float>(remaining / game.Config().powerUpSeconds);
        DrawRectangleRounded({badge.x + 4, badge.y + 30, (badge.width - 8) * fraction, 6}, 1.0f, 4, theme::kText);
        DrawTextCentered(TextFormat("MODE: AI   %.1f s", remaining), static_cast<int>(badge.x + badge.width / 2),
                         static_cast<int>(badge.y + 6), 22, theme::kEye);
    } else {
        DrawTextCentered("MODE: HUMAN", static_cast<int>(badge.x + badge.width / 2), static_cast<int>(badge.y + 10),
                         22, theme::kEye);
    }

    const Grid& g = game.GetGrid();
    const char* size = TextFormat("Grid %d x %d  [%d]", g.Width(), g.Height(), view.presetIndex + 1);
    DrawText(size, Renderer::kBoardWidth - MeasureText(size, 22) - 20, 22, 22, theme::kTextDim);
    if (view.scenario) {
        const char* label = TextFormat("Scenario: %s", view.scenario);
        DrawText(label, Renderer::kBoardWidth + 16, 22, 20, theme::kHeading);
    }
}

int PanelHeading(const char* text, int x, int y) {
    DrawText(text, x, y, 20, theme::kHeading);
    return y + 30;
}

void DrawPanel(const Game& game, const AiPlan& plan, const ViewState& view) {
    const int x0 = Renderer::kBoardWidth;
    DrawRectangle(x0, Renderer::kHudHeight, Renderer::kPanelWidth, Renderer::kBoardHeight, theme::kPanel);
    const int x = x0 + 18;
    int y = Renderer::kHudHeight + 16;

    // Cost legend
    y = PanelHeading("CELL COST", x, y);
    for (int cost = 1; cost <= 5; ++cost) {
        DrawRectangle(x, y, 26, 26, theme::CostColor(cost));
        DrawRectangleLines(x, y, 26, 26, theme::kGridLine);
        DrawText(TextFormat("%d  %s", cost, theme::kCostNames[cost - 1]), x + 38, y + 4, 20, theme::kText);
        y += 32;
    }
    DrawText("Hotzones cost more to cross.", x, y + 2, 16, theme::kTextDim);
    DrawText("All cells can be entered.", x, y + 20, 16, theme::kTextDim);
    y += 52;

    // Items
    y = PanelHeading("ITEMS", x, y);
    DrawFruitShape(FruitKind::Regular, {x + 13.0f, y + 13.0f}, 30.0f, GetTime());
    DrawText("Fruit  +1", x + 38, y + 4, 20, theme::kText);
    y += 34;
    DrawFruitShape(FruitKind::PowerUp, {x + 13.0f, y + 13.0f}, 30.0f, GetTime());
    DrawText(TextFormat("Power-up: AI %.0f s", game.Config().powerUpSeconds), x + 38, y + 4, 20, theme::kText);
    y += 34;
    DrawRectangleRounded({static_cast<float>(x), static_cast<float>(y), 12, 26}, 0.3f, 4, theme::kHumanBody);
    DrawRectangleRounded({x + 14.0f, static_cast<float>(y), 12, 26}, 0.3f, 4, theme::kAiBody);
    DrawText("Snake: you / AI", x + 38, y + 4, 20, theme::kText);
    y += 44;

    // Route information
    y = PanelHeading(game.GetMode() == Mode::AI ? "AI ROUTE" : "AI ROUTE (preview)", x, y);
    if (!view.showRoute) {
        DrawText("Hidden (press V)", x, y, 18, theme::kTextDim);
        y += 24;
    } else if (game.GetStatus() == Status::GameOver) {
        DrawText("-", x, y, 18, theme::kTextDim);
        y += 24;
    } else if (plan.route.found) {
        DrawLineEx({x + 0.0f, y + 9.0f}, {x + 26.0f, y + 9.0f}, 5.0f, theme::kRoute);
        DrawText(TextFormat("Cheapest: cost %d, %d moves", plan.route.totalCost, plan.route.Steps()), x + 34, y, 18,
                 theme::kText);
        y += 26;
        for (int i = 0; i < 4; ++i) DrawCircle(x + 3 + i * 7, y + 9, 2.5f, theme::kCompareRoute);
        DrawText(TextFormat("Fewest:   cost %d, %d moves", plan.fewestSteps.totalCost, plan.fewestSteps.Steps()),
                 x + 34, y, 18, theme::kText);
        y += 26;
        const int saved = plan.fewestSteps.totalCost - plan.route.totalCost;
        DrawText(saved > 0 ? TextFormat("Detour saves %d cost", saved) : "Fewest moves is cheapest", x, y, 18,
                 saved > 0 ? theme::kRoute : theme::kTextDim);
        y += 24;
    } else if (plan.move) {
        DrawText("No route to any fruit:", x, y, 18, theme::kText);
        DrawText(TextFormat("safe move %s", ToString(*plan.move)), x, y + 22, 18, theme::kText);
        y += 48;
    } else {
        DrawText("No legal move left", x, y, 18, theme::kText);
        y += 24;
    }
    DrawText(TextFormat("Replans this round: %d", view.replanCount), x, y, 18, theme::kTextDim);
    y += 40;

    // Controls
    y = PanelHeading("CONTROLS", x, y);
    const char* lines[] = {"Arrows / WASD   move", "R   restart (game over)", "1 2 3   grid size",
                           "V   route overlay", "Esc   quit"};
    for (const char* line : lines) {
        DrawText(line, x, y, 18, theme::kText);
        y += 24;
    }
}

}  // namespace

void Renderer::Draw(const Game& game, const AiPlan& preview, const ViewState& view) const {
    ClearBackground(theme::kBackground);
    const BoardGeometry geo = MakeGeometry(game.GetGrid());
    DrawBoard(game.GetGrid(), geo);
    if (view.showRoute && game.GetStatus() == Status::Playing) DrawRoute(game, preview, geo);
    DrawFruits(game, geo);
    DrawSnake(game, geo);
    if (game.GetStatus() == Status::GameOver) DrawGameOver(game);
    if (game.IsWaitingForStart()) DrawStartPrompt();
    DrawHud(game, view);
    DrawPanel(game, preview, view);
}

}  // namespace snake
