#include "../include/BottomPanel.h"
#include <algorithm>
#include <cmath>

namespace {
const Color PANEL_BG{35, 35, 41, 255};
const Color PANEL_BORDER{55, 55, 65, 255};
const Color CHIP_BG{45, 45, 54, 255};
const Color SELECTED_BG{64, 62, 106, 255};
const Color LABEL{200, 200, 208, 190};
const Color DANGER{255, 110, 110, 255};
const float WIDTH_VALUES[3] = {2, 4, 6}; // thin, regular, bold

const Color BORDER_COLORS[6] = {{235, 235, 240, 255}, {255, 128, 128, 255},
                                {110, 220, 150, 255}, {100, 170, 255, 255},
                                {170, 150, 255, 255}, {255, 205, 100, 255}};
const Color BODY_COLORS[4] = {{0, 0, 0, 0},
                              {38, 38, 70, 255},
                              {30, 48, 80, 255},
                              {30, 62, 48, 255}};

constexpr float W = 766.0f, H = 66.0f, MARGIN = 27.0f; // design size (px)
constexpr float SWATCH_R = 12.0f;

Rectangle Box(Vector2 c, float w, float h) {
  return {c.x - w / 2, c.y - h / 2, w, h};
}
} // namespace

BottomPanel::BottomPanel(float s) : scale(s) {}

Vector2 BottomPanel::Origin() const {
  return {((float)GetScreenWidth() - W * scale) / 2.0f,
          (float)GetScreenHeight() - (H + MARGIN) * scale};
}
Vector2 BottomPanel::P(float x, float y) const {
  Vector2 o = Origin();
  return {o.x + x * scale, o.y + y * scale};
}
Vector2 BottomPanel::BorderPos(int i) const { return P(179 + 33.0f * i, 43); }
Vector2 BottomPanel::BodyPos(int i) const { return P(404 + 33.0f * i, 43); }
Vector2 BottomPanel::WidthPos(int i) const { return P(570 + 42.5f * i, 41); }
Vector2 BottomPanel::DeletePos() const { return P(728, 33); }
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
   if (!visible) return false;
  Vector2 o = Origin();
  return CheckCollisionPointRec(p, {o.x, o.y, W * scale, H * scale});
}

BottomPanel::Hit BottomPanel::HitTest(Vector2 p) const {
  Hit r;
  if (!Contains(p))
    return r;
  r.part = Part::Panel;
  float sr = SWATCH_R * scale;

  for (int i = 0; i < 6; i++)
    if (CheckCollisionPointCircle(p, BorderPos(i), sr))
      return {Part::Border, i};
      
  if (fillEnabled) 
    {
      for (int i = 0; i < 4; i++)
      if (CheckCollisionPointCircle(p, BodyPos(i), sr))
        return {Part::Body, i};
    }

  if (widthEnabled)
  {
    for (int i = 0; i < 3; i++)
    if (CheckCollisionPointRec(p, Box(WidthPos(i), 40 * scale, 40 * scale)))
      return {Part::Width, i};
  }
  

  if (CheckCollisionPointRec(p, Box(DeletePos(), 32 * scale, 32 * scale)))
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
  auto k = [&](float v) { return v * scale; };
  auto pt = [&](float x, float y) { return Vector2{c.x + k(x), c.y + k(y)}; };
  const Color col{210, 210, 216, 255};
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
  auto k = [&](float v) { return v * scale; };
  float t = std::max(1.0f, k(1.5f));
  DrawLineEx({c.x - k(8), c.y - k(5)}, {c.x + k(8), c.y - k(5)}, t, DANGER);
  DrawLineEx({c.x - k(3), c.y - k(8)}, {c.x + k(3), c.y - k(8)}, t, DANGER);
  DrawRectangleRoundedLinesEx({c.x - k(6), c.y - k(5), k(12), k(14)}, 0.2f, 4, t, DANGER);
  DrawLineEx({c.x - k(2), c.y - k(1)}, {c.x - k(2), c.y + k(5)}, t, DANGER);
  DrawLineEx({c.x + k(2), c.y - k(1)}, {c.x + k(2), c.y + k(5)}, t, DANGER);
}

void BottomPanel::Draw() const {
   if (!visible) return;
  auto k = [&](float v) { return v * scale; };
  auto fs = [&](float v) { return (int)std::round(v * scale); };
  Vector2 o = Origin();
  Rectangle panel{o.x, o.y, k(W), k(H)};

  // shadow, background, border
  DrawRectangleRounded({panel.x - 1, panel.y + 2, panel.width + 2, panel.height + 4},
                       0.25f, 12, {0, 0, 0, 45});
  DrawRectangleRounded(panel, 0.25f, 12, PANEL_BG);
  DrawRectangleRoundedLinesEx(panel, 0.25f, 12, 1.0f, PANEL_BORDER);

  // dividers
  const float dividers[4] = {150, 375, 534, 691};
  for (float x : dividers)
    DrawLineV(P(x, 16), P(x, 50), PANEL_BORDER);

  // tool chip
  DrawToolGlyph(P(36, 33));
static const char *toolNames[] = {"Hand",    "Select",  "Rectangle", "Diamond",
                                  "Ellipse", "Arrow",   "Line",      "Pencil",
                                  "Text",    "Twinkle", "Eraser"};
const char *toolName = (tool >= 0 && tool < 11) ? toolNames[tool] : "";
DrawText(toolName, (int)P(53, 26).x, (int)P(53, 26).y, fs(14), {240, 240, 245, 255});

  // labels
  DrawText("Border", (int)P(166, 11).x, (int)P(166, 11).y, fs(11), LABEL);
  DrawText("Body", (int)P(391, 11).x, (int)P(391, 11).y, fs(11), LABEL);
  DrawText("Width", (int)P(550, 6).x, (int)P(550, 6).y, fs(11), LABEL);

  // border swatches
  for (int i = 0; i < 6; i++) {
    Vector2 c = BorderPos(i);
    DrawCircleV(c, k(SWATCH_R), BORDER_COLORS[i]);
    if (i == selBorder)
      DrawRing(c, k(SWATCH_R + 2), k(SWATCH_R + 4), 0, 360, 32, WHITE);
  }

  // body swatches (index 0 = none, drawn with a slash)
  for (int i = 0; i < 4; i++) {
    Vector2 c = BodyPos(i);
    if (i == 0) {
      DrawCircleV(c, k(SWATCH_R), {50, 50, 58, 255});
      DrawLineEx({c.x - k(8), c.y + k(8)}, {c.x + k(8), c.y - k(8)}, k(2), DANGER);
    } else {
      DrawCircleV(c, k(SWATCH_R), BODY_COLORS[i]);
      DrawRing(c, k(SWATCH_R - 1), k(SWATCH_R), 0, 360, 32, PANEL_BORDER);
    }
    if (i == selBody)
      DrawRing(c, k(SWATCH_R + 2), k(SWATCH_R + 4), 0, 360, 32, WHITE);
  }
  // shapes that cannot be filled: dim the segment
if (!fillEnabled)
  DrawRectangleRec({P(388, 8).x, P(388, 8).y, k(140), k(52)}, Fade(PANEL_BG, 0.7f));

  // width options
   // width options
  for (int i = 0; i < 3; i++) {
    Vector2 c = WidthPos(i);
    if (i == selWidth)
      DrawRectangleRounded(Box(c, k(40), k(40)), 0.3f, 8, SELECTED_BG);
    DrawRectangleRounded(Box(c, k(20), k(WIDTH_VALUES[i])), 1.0f, 4, WHITE);
  }

  // shapes without an outline (text): dim the width segment
  if (!widthEnabled)
    DrawRectangleRec({P(548, 8).x, P(548, 8).y, k(135), k(52)}, Fade(PANEL_BG, 0.7f));

  // delete
  DrawTrash(DeletePos());
}