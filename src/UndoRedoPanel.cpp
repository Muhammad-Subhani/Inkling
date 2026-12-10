#include "../include/UndoRedoPanel.h"
#include "../include/Bar.h"
#include <algorithm>
#include <cmath>
#include <raylib.h>

namespace {
constexpr float PAD = 4.0f;
constexpr float BTN = UndoRedoPanel::HEIGHT - 2.0f * PAD; // 24px square
constexpr float INNER_GAP = 2.0f;

const Color ICON_IDLE = {210, 210, 216, 255};
const Color ICON_DISABLED = {210, 210, 216, 70};

Vector2 RotateVec(Vector2 v, float deg) {
  float a = deg * DEG2RAD;
  return {v.x * std::cos(a) - v.y * std::sin(a),
          v.x * std::sin(a) + v.y * std::cos(a)};
}

// Curved arrow made of short line segments. mirror=false is undo (head at the
// upper left), mirror=true is redo (the same shape flipped horizontally).
// Tweak START_DEG / END_DEG / r if you want a different look.
void DrawCurvedArrow(Vector2 c, float r, float thick, bool mirror, Color col) {
  const float sx = mirror ? -1.0f : 1.0f;
  const float START_DEG = 60.0f, END_DEG = -160.0f;
  const int STEPS = 16;
  auto pt = [&](float deg) {
    float a = deg * DEG2RAD;
    return Vector2{c.x + sx * r * std::cos(a), c.y + r * std::sin(a)};
  };

  Vector2 prev = pt(START_DEG), last = prev;
  DrawCircleV(prev, thick / 2.0f, col); // round cap
  for (int i = 1; i <= STEPS; i++) {
    float deg = START_DEG + (END_DEG - START_DEG) * i / STEPS;
    Vector2 p = pt(deg);
    DrawLineEx(prev, p, thick, col);
    DrawCircleV(p, thick / 2.0f, col);
    last = prev;
    prev = p;
  }

  // arrowhead at the end of the arc, pointing along the direction of travel
  Vector2 tip = prev;
  Vector2 d = {tip.x - last.x, tip.y - last.y};
  float len = std::sqrt(d.x * d.x + d.y * d.y);
  if (len == 0.0f)
    return;
  Vector2 back = {-d.x / len * 5.0f, -d.y / len * 5.0f};
  Vector2 h1 = RotateVec(back, 40.0f), h2 = RotateVec(back, -40.0f);
  DrawLineEx(tip, {tip.x + h1.x, tip.y + h1.y}, thick, col);
  DrawLineEx(tip, {tip.x + h2.x, tip.y + h2.y}, thick, col);
}
} // namespace

void UndoRedoPanel::UpdateLayout() {
  // same corner offsets ZoomIndicator uses, but pinned to the corner itself
  bounds_ = {(float)GetScreenWidth() - WIDTH - ToolbarConfig::TOOLBAR_LEFT,
             (float)GetScreenHeight() - HEIGHT - ToolbarConfig::TOOLBAR_LEFT,
             WIDTH, HEIGHT};
  btn_[0] = {bounds_.x + PAD, bounds_.y + PAD, BTN, BTN};
  btn_[1] = {bounds_.x + PAD + BTN + INNER_GAP, bounds_.y + PAD, BTN, BTN};
}

UndoRedoPanel::Action UndoRedoPanel::Update(Vector2 mouse, bool canUndo,
                                            bool canRedo) {
  enabled_[0] = canUndo;
  enabled_[1] = canRedo;

  float dt = GetFrameTime();
  if (dt <= 0.0f || dt > 0.1f)
    dt = 1.0f / 60.0f;
  float speed = dt / ToolbarConfig::TRANSITION_TIME; // same 120ms as the toolbar

  Action action = Action::None;
  hot_ = -1;
  for (int i = 0; i < 2; i++) {
    bool over = CheckCollisionPointRec(mouse, btn_[i]);
    if (over)
      hot_ = i;
    bool live = over && enabled_[i];
    hover_[i] = live ? std::min(1.0f, hover_[i] + speed)
                     : std::max(0.0f, hover_[i] - speed);
    if (live && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
      action = (i == 0) ? Action::Undo : Action::Redo;
  }
  return action;
}

void UndoRedoPanel::Draw() const {
  DrawRectangleRounded(bounds_, ToolbarConfig::PANEL_ROUNDNESS,
                       ToolbarConfig::PANEL_ROUND_SEGMENTS,
                       ToolbarConfig::PANEL_BG);

  for (int i = 0; i < 2; i++) {
    if (hover_[i] > 0.0f)
      DrawRectangleRounded(btn_[i], 0.35f, 6,
                           Color{255, 255, 255, (unsigned char)(20 * hover_[i])});
    Color col = enabled_[i] ? ColorLerp(ICON_IDLE, WHITE, hover_[i])
                            : ICON_DISABLED;
    Vector2 c = {btn_[i].x + btn_[i].width / 2.0f,
                 btn_[i].y + btn_[i].height / 2.0f + 1.0f};
    DrawCurvedArrow(c, 6.5f, 1.8f, i == 1, col);
  }

  // tooltip above the hovered button, same look as the toolbar's
  if (hot_ != -1) {
    const char *tip = (hot_ == 0) ? "Undo - Ctrl+Z" : "Redo - Ctrl+Y";
    const int fontSize = 11;
    const float padX = 8.0f, padY = 4.0f;
    float w = MeasureText(tip, fontSize) + 2 * padX;
    float h = fontSize + 2 * padY;
    float x = btn_[hot_].x + btn_[hot_].width / 2.0f - w / 2.0f;
    x = std::min(x, (float)GetScreenWidth() - 8.0f - w); // keep on screen
    Rectangle tt = {x, bounds_.y - h - 8.0f, w, h};
    DrawRectangleRounded(tt, 0.35f, 6, Color{24, 24, 28, 245});
    DrawRectangleRoundedLinesEx(tt, 0.35f, 6, 1.0f, Color{55, 55, 65, 255});
    DrawText(tip, (int)(tt.x + padX), (int)(tt.y + padY), fontSize,
             Color{240, 240, 245, 255});
  }
}

bool UndoRedoPanel::Contains(Vector2 p) const {
  return CheckCollisionPointRec(p, bounds_);
}