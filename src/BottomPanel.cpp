#include "../include/BottomPanel.h"
#include "../include/Fonts.h"
#include "../include/Theme.h"
#include <algorithm>
#include <cmath>

namespace {
const Color PANEL_BG = Theme::PANEL_BG;         // #1B1A1F
const Color PANEL_BORDER = Theme::PANEL_BORDER; // #2B2A2F
const Color DIVIDER_COLOR{34, 33, 38, 255};     // #222126
const Color CHIP_BG{38, 38, 47, 255};           // #26262F
const Color CHIP_FG{230, 229, 234, 255};        // #E6E5EA
const Color SELECTED_BG = Theme::ACCENT_BG;     // #3B386F
const Color LABEL_COLOR{138, 138, 147, 255};    // #8A8A93
const Color RING_COLOR{235, 234, 240, 255};
const Color NONE_CIRCLE_BG{28, 27, 34, 255};
const Color NONE_SLASH_COLOR{250, 145, 150, 255}; // #FA9196
const Color DANGER{228, 103, 107, 255};           // #E4676B
const Color DANGER_HOVER_BG{228, 103, 107, 28};
const float WIDTH_VALUES[3] = {2, 4, 6}; // thin, regular, bold

const Color BORDER_COLORS[6] = {{230, 229, 234, 255},  // #E6E5EA
                                {253, 139, 140, 255},  // #FD8B8C
                                {126, 225, 160, 255},  // #7EE1A0
                                {125, 183, 255, 255},  // #7DB7FF
                                {164, 160, 254, 255},  // #A4A0FE
                                {255, 212, 120, 255}}; // #FFD478
const Color BODY_COLORS[4] = {{0, 0, 0, 0},
                              {51, 50, 92, 255},  // #33325C
                              {37, 55, 79, 255},  // #25374F
                              {37, 64, 47, 255}}; // #25402F

constexpr float W = 757.0f, H = 65.0f, MARGIN = 25.0f; // design size (px)
constexpr float PANEL_RADIUS = 13.0f;
constexpr float SWATCH_SIZE = 24.0f;
constexpr float SWATCH_RADIUS = 5.5f;
constexpr float SWATCH_RING_SIZE = 30.0f;
constexpr float SWATCH_RING_RADIUS = 8.0f;
constexpr float SWATCH_STEP = 33.0f;
constexpr float WIDTH_BTN_W = 38.0f;
constexpr float WIDTH_BTN_H = 34.0f;
constexpr float WIDTH_BTN_RADIUS = 8.0f;
constexpr float DELETE_BTN_SIZE = 34.0f;
constexpr float DELETE_BTN_RADIUS = 8.0f;

Rectangle Box(Vector2 c, float w, float h) {
  return {c.x - w / 2, c.y - h / 2, w, h};
}
} // namespace

BottomPanel::BottomPanel(float s) : scale(s) {}

float BottomPanel::EffectiveScale() const {
  float availW = (float)GetScreenWidth() - 330.0f;
  if (availW <= 0.0f)
    return scale;
  return std::min(scale, std::max(0.55f, availW / W));
}
Vector2 BottomPanel::Origin() const {
  float s = EffectiveScale();
  return {((float)GetScreenWidth() - W * s) / 2.0f,
          (float)GetScreenHeight() - (H + MARGIN) * s};
}
Rectangle BottomPanel::PanelRect() const {
  float s = EffectiveScale();
  Vector2 o = Origin();
  return {o.x, o.y, W * s, H * s};
}
Vector2 BottomPanel::P(float x, float y) const {
  float s = EffectiveScale();
  Vector2 o = Origin();
  return {o.x + x * s, o.y + y * s};
}
Vector2 BottomPanel::BorderPos(int i) const {
  return P(179.0f + SWATCH_STEP * i, 41.5f);
}
Vector2 BottomPanel::BodyPos(int i) const {
  return P(404.0f + SWATCH_STEP * i, 41.5f);
}
Vector2 BottomPanel::WidthPos(int i) const {
  return P(570.0f + 42.5f * i, 40.5f);
}
Vector2 BottomPanel::DeletePos() const { return P(724.0f, 32.5f); }
Color BottomPanel::GetBodyColor() const {
  return selBody >= 0 ? BODY_COLORS[selBody] : BODY_COLORS[0];
}
float BottomPanel::GetWidthValue() const {
  return WIDTH_VALUES[selWidth >= 0 && selWidth < 3 ? selWidth : 1];
}
void BottomPanel::SetWidthValue(float t) {
  // pick the closest option, so an odd thickness still highlights something
  int best = 0;
  for (int i = 1; i < 3; i++)
    if (std::fabs(WIDTH_VALUES[i] - t) < std::fabs(WIDTH_VALUES[best] - t))
      best = i;
  selWidth = best;
}
void BottomPanel::SetBodyColor(Color c) {
  selBody = -1;
  if (c.a == 0) { // any transparent colour means "none"
    selBody = 0;
    return;
  }
  for (int i = 1; i < 4; i++)
    if (c.r == BODY_COLORS[i].r && c.g == BODY_COLORS[i].g &&
        c.b == BODY_COLORS[i].b && c.a == BODY_COLORS[i].a) {
      selBody = i;
      return;
    }
}

Color BottomPanel::GetBorderColor() const {
  return selBorder >= 0 ? BORDER_COLORS[selBorder] : WHITE;
}
void BottomPanel::SetBorderColor(Color c) {
  auto same = [](Color a, Color b) {
    return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a;
  };
  selBorder = -1; // colour not in the palette -> nothing highlighted
  for (int i = 0; i < 6; i++)
    if (same(c, BORDER_COLORS[i])) {
      selBorder = i;
      return;
    }
  if (same(c, WHITE)) // a shape's default colour counts as the first swatch
    selBorder = 0;
}

bool BottomPanel::Contains(Vector2 p) const {
  if (!visible)
    return false;
  return CheckCollisionPointRec(p, PanelRect());
}

void BottomPanel::UpdateHover(Vector2 p) {
  hover = visible ? HitTest(p) : Hit{};
}

BottomPanel::Hit BottomPanel::HitTest(Vector2 p) const {
  Hit r;
  if (!Contains(p))
    return r;
  r.part = Part::Panel;
  float s = EffectiveScale();
  float sw = SWATCH_SIZE * s;

  for (int i = 0; i < 6; i++)
    if (CheckCollisionPointRec(p, Box(BorderPos(i), sw, sw)))
      return {Part::Border, i};

  if (fillEnabled) {
    for (int i = 0; i < 4; i++)
      if (CheckCollisionPointRec(p, Box(BodyPos(i), sw, sw)))
        return {Part::Body, i};
  }

  if (widthEnabled) {
    for (int i = 0; i < 3; i++)
      if (CheckCollisionPointRec(
              p, Box(WidthPos(i), WIDTH_BTN_W * s, WIDTH_BTN_H * s)))
        return {Part::Width, i};
  }

  if (CheckCollisionPointRec(
          p, Box(DeletePos(), DELETE_BTN_SIZE * s, DELETE_BTN_SIZE * s)))
    return {Part::Delete, 0};
  return r;
}

BottomPanel::Hit BottomPanel::HandleClick(Vector2 p) {
  Hit h = HitTest(p);
  switch (h.part) {
  case Part::Border: selBorder = h.index; break;
  case Part::Body:   selBody = h.index; break;
  case Part::Width:  selWidth = h.index; break;
  default: break; // Delete: handle in main.cpp
  }
  return h;
}

void BottomPanel::DrawToolGlyph(Vector2 c) const {
  float s = EffectiveScale();
  auto k = [&](float v) { return v * s; };
  auto pt = [&](float x, float y) { return Vector2{c.x + k(x), c.y + k(y)}; };
  const Color col = CHIP_FG;
  const float t = std::max(1.0f, k(1.5f));
  auto seg = [&](float x1, float y1, float x2, float y2) {
    DrawLineEx(pt(x1, y1), pt(x2, y2), t, col);
  };

  switch (tool) {
  case 0: // Hand: palm + four fingers
    DrawRectangleRoundedLinesEx(Box(pt(0, 3.5f), k(10), k(7)), 0.3f, 4, t, col);
    for (int i = 0; i < 4; i++)
      seg(-3.75f + 2.5f * i, 0, -3.75f + 2.5f * i, -6);
    break;
  case 1: { // Select: mouse cursor
    const float p[7][2] = {{-4, -7}, {-4, 5}, {-1, 2.5f}, {1.5f, 7.5f},
                           {3.5f, 6.5f}, {1, 1.5f}, {5, 1.5f}};
    for (int i = 0; i < 7; i++)
      seg(p[i][0], p[i][1], p[(i + 1) % 7][0], p[(i + 1) % 7][1]);
    break;
  }
  case 2: // Rectangle
    DrawRectangleRoundedLinesEx(Box(c, k(14), k(10)), 0.2f, 4, t, col);
    break;
  case 3: // Diamond
    seg(0, -7, 8, 0);
    seg(8, 0, 0, 7);
    seg(0, 7, -8, 0);
    seg(-8, 0, 0, -7);
    break;
  case 4: // Ellipse
    DrawEllipseLines((int)c.x, (int)c.y, k(8), k(5.5f), col);
    break;
  case 5: // Arrow
    seg(-7, 5, 7, -5);
    seg(7, -5, 1, -5);
    seg(7, -5, 7, 1);
    break;
  case 6: // Line
    seg(-7, 5, 7, -5);
    break;
  case 7: // Pencil: squiggle
    seg(-8, 3, -4, -3);
    seg(-4, -3, 0, 3);
    seg(0, 3, 4, -3);
    seg(4, -3, 8, 3);
    break;
  case 8: // Text: a "T"
    seg(-6, -6, 6, -6);
    seg(0, -6, 0, 6);
    break;
  case 9: // Twinkle: sparkle
    seg(0, -8, 0, 8);
    seg(-8, 0, 8, 0);
    seg(-4, -4, 4, 4);
    seg(-4, 4, 4, -4);
    break;
  case 10: // Eraser
    DrawRectangleRoundedLinesEx(Box(c, k(14), k(9)), 0.25f, 4, t, col);
    seg(-2, -4.5f, -2, 4.5f);
    break;
  default:
    break;
  }
}

void BottomPanel::DrawTrash(Vector2 c) const {
  float s = EffectiveScale();
  auto k = [&](float v) { return v * s; };
  float t = std::max(1.0f, k(1.5f));
  DrawLineEx({c.x - k(8), c.y - k(5)}, {c.x + k(8), c.y - k(5)}, t, DANGER);
  DrawLineEx({c.x - k(3), c.y - k(8)}, {c.x + k(3), c.y - k(8)}, t, DANGER);
  DrawRectangleRoundedLinesEx({c.x - k(6), c.y - k(5), k(12), k(14)}, 0.2f, 4, t, DANGER);
  DrawLineEx({c.x - k(2), c.y - k(1)}, {c.x - k(2), c.y + k(5)}, t, DANGER);
  DrawLineEx({c.x + k(2), c.y - k(1)}, {c.x + k(2), c.y + k(5)}, t, DANGER);
}

void BottomPanel::Draw() const {
  if (!visible)
    return;
  float s = EffectiveScale();
  auto k = [&](float v) { return v * s; };
  Rectangle panel = PanelRect();
  float panelRoundness = Theme::RoundnessFor(panel, k(PANEL_RADIUS));

  // shadow, background, border
  DrawRectangleRounded(
      {panel.x - 1.0f, panel.y + 3.0f, panel.width + 2.0f, panel.height + 4.0f},
      panelRoundness, Theme::PANEL_SEGMENTS, Theme::PANEL_SHADOW);
  DrawRectangleRounded(panel, panelRoundness, Theme::PANEL_SEGMENTS, PANEL_BG);
  DrawRectangleRoundedLinesEx(panel, panelRoundness, Theme::PANEL_SEGMENTS,
                              1.0f, PANEL_BORDER);

  // subtle 1 px vertical dividers
  const float dividers[4] = {150.0f, 374.0f, 533.0f, 691.0f};
  for (float x : dividers)
    DrawLineEx(P(x, 16.0f), P(x, 49.0f), 1.0f, DIVIDER_COLOR);

  // shape-name chip
  Rectangle chipRect{P(16.0f, 12.5f).x, P(16.0f, 12.5f).y, k(118.0f), k(40.0f)};
  DrawRectangleRounded(chipRect, Theme::RoundnessFor(chipRect, k(9.0f)), 8,
                       CHIP_BG);
  DrawToolGlyph(P(35.0f, 32.5f));
  static const char *toolNames[] = {"Hand",    "Select",  "Rectangle", "Diamond",
                                    "Ellipse", "Arrow",   "Line",      "Pencil",
                                    "Text",    "Twinkle", "Eraser"};
  const char *label =
      (tool >= 0 && tool < 11) ? toolNames[tool] : toolName.c_str();
  const Font &chipFont = AppFonts::UiMedium();
  float chipFontSize = k(14.0f);
  Vector2 chipTextSz = MeasureTextEx(chipFont, label, chipFontSize, 0.0f);
  DrawTextEx(chipFont, label,
             {P(51.0f, 0.0f).x,
              chipRect.y + (chipRect.height - chipTextSz.y) * 0.5f},
             chipFontSize, 0.0f, CHIP_FG);

  // group labels (Inter)
  const Font &labelFont = AppFonts::UiRegular();
  float labelFontSize = k(11.5f);
  DrawTextEx(labelFont, "Border", P(167.0f, 9.0f), labelFontSize, 0.0f,
             LABEL_COLOR);
  DrawTextEx(labelFont, "Body", P(392.0f, 9.0f), labelFontSize, 0.0f,
             LABEL_COLOR);
  DrawTextEx(labelFont, "Width", P(551.0f, 7.0f), labelFontSize, 0.0f,
             LABEL_COLOR);

  // border swatches (rounded boxes)
  float sw = k(SWATCH_SIZE);
  float swRound = Theme::RoundnessFor({0, 0, sw, sw}, k(SWATCH_RADIUS));
  float ringSz = k(SWATCH_RING_SIZE);
  float ringRound =
      Theme::RoundnessFor({0, 0, ringSz, ringSz}, k(SWATCH_RING_RADIUS));
  float ringThick = std::max(1.5f, k(1.8f));

  for (int i = 0; i < 6; i++) {
    Vector2 c = BorderPos(i);
    DrawRectangleRounded(Box(c, sw, sw), swRound, 8, BORDER_COLORS[i]);
    if (i == selBorder)
      DrawRectangleRoundedLinesEx(Box(c, ringSz, ringSz), ringRound, 8,
                                  ringThick, RING_COLOR);
  }

  // body swatches (rounded boxes; index 0 = none, dark box with diagonal red slash)
  for (int i = 0; i < 4; i++) {
    Vector2 c = BodyPos(i);
    Rectangle box = Box(c, sw, sw);
    if (i == 0) {
      DrawRectangleRounded(box, swRound, 8, NONE_CIRCLE_BG);
      DrawRectangleRoundedLinesEx(box, swRound, 8, 1.0f, {48, 47, 56, 255});
      DrawLineEx({c.x - k(6.5f), c.y + k(6.5f)},
                 {c.x + k(6.5f), c.y - k(6.5f)}, k(2.0f), NONE_SLASH_COLOR);
    } else {
      DrawRectangleRounded(box, swRound, 8, BODY_COLORS[i]);
    }
    if (i == selBody)
      DrawRectangleRoundedLinesEx(Box(c, ringSz, ringSz), ringRound, 8,
                                  ringThick, RING_COLOR);
  }
  // shapes that cannot be filled: dim the segment
  if (!fillEnabled)
    DrawRectangleRec({P(384.0f, 6.0f).x, P(384.0f, 6.0f).y, k(142.0f), k(53.0f)},
                     Fade(PANEL_BG, 0.72f));

  // width options
  for (int i = 0; i < 3; i++) {
    Vector2 c = WidthPos(i);
    Rectangle btnBox = Box(c, k(WIDTH_BTN_W), k(WIDTH_BTN_H));
    float btnRound = Theme::RoundnessFor(btnBox, k(WIDTH_BTN_RADIUS));
    if (i == selWidth) {
      DrawRectangleRounded(btnBox, btnRound, 8, SELECTED_BG);
    } else if (widthEnabled && hover.part == Part::Width && hover.index == i) {
      DrawRectangleRounded(btnBox, btnRound, 8, Theme::PANEL_HOVER_BG);
    }
    DrawRectangleRounded(Box(c, k(19.0f), k(WIDTH_VALUES[i])), 1.0f, 4, CHIP_FG);
  }

  // shapes without an outline (text): dim the width segment
  if (!widthEnabled)
    DrawRectangleRec({P(543.0f, 5.0f).x, P(543.0f, 5.0f).y, k(140.0f), k(55.0f)},
                     Fade(PANEL_BG, 0.72f));

  // delete button (no background until hovered)
  Vector2 delCenter = DeletePos();
  if (hover.part == Part::Delete) {
    Rectangle delBox = Box(delCenter, k(DELETE_BTN_SIZE), k(DELETE_BTN_SIZE));
    DrawRectangleRounded(delBox,
                         Theme::RoundnessFor(delBox, k(DELETE_BTN_RADIUS)), 8,
                         DANGER_HOVER_BG);
  }
  DrawTrash(delCenter);
}