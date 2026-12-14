#include "../include/ZoomIndicator.h"
#include "../include/Fonts.h"
#include "../include/Theme.h"
#include <algorithm>
#include <cmath>
#include <raylib.h>
#include <string>

namespace {
constexpr float PANEL_HEIGHT = 48.0f;
constexpr float PADDING_X = 6.0f;
constexpr float BTN_SIZE = 36.0f;
constexpr float LABEL_MIN_WIDTH = 56.0f;
constexpr float ZOOM_FONT_SIZE = 14.0f;
constexpr float BTN_RADIUS = 8.0f;
constexpr float SYMBOL_HALF_LEN = 5.5f;
constexpr float SYMBOL_THICKNESS = 1.75f;

std::string FormatZoomLabel(float zoom) {
  return std::to_string((int)std::round(zoom * 100.0f)) + "%";
}
} // namespace

void ZoomIndicator::UpdateLayout(float zoom) {
  const Font &font = AppFonts::UiMedium();
  std::string label = FormatZoomLabel(zoom);
  Vector2 textSize = MeasureTextEx(font, label.c_str(), ZOOM_FONT_SIZE, 0.0f);
  float labelW = std::max(LABEL_MIN_WIDTH, textSize.x + 12.0f);
  float width = PADDING_X * 2.0f + BTN_SIZE * 2.0f + labelW;

  bounds = {(float)GetScreenWidth() - width - Theme::EDGE_MARGIN,
            (float)GetScreenHeight() - PANEL_HEIGHT - Theme::EDGE_MARGIN, width,
            PANEL_HEIGHT};

  float btnY = bounds.y + (PANEL_HEIGHT - BTN_SIZE) * 0.5f;
  minusBounds = {bounds.x + PADDING_X, btnY, BTN_SIZE, BTN_SIZE};
  labelBounds = {minusBounds.x + BTN_SIZE, btnY, labelW, BTN_SIZE};
  plusBounds = {labelBounds.x + labelW, btnY, BTN_SIZE, BTN_SIZE};
}

void ZoomIndicator::UpdateHover(Vector2 mouse) {
  hoverMinus = CheckCollisionPointRec(mouse, minusBounds);
  hoverLabel = CheckCollisionPointRec(mouse, labelBounds);
  hoverPlus = CheckCollisionPointRec(mouse, plusBounds);
}

bool ZoomIndicator::HandleClick(Vector2 mouse, float &zoom, float minZoom,
                                float maxZoom) {
  if (CheckCollisionPointRec(mouse, minusBounds)) {
    zoom = std::clamp(zoom / 1.1f, minZoom, maxZoom);
    return true;
  }
  if (CheckCollisionPointRec(mouse, plusBounds)) {
    zoom = std::clamp(zoom * 1.1f, minZoom, maxZoom);
    return true;
  }
  if (CheckCollisionPointRec(mouse, labelBounds)) {
    zoom = std::clamp(1.0f, minZoom, maxZoom);
    return true;
  }
  return false;
}

void ZoomIndicator::Draw(float zoom) const {
  Theme::DrawFloatingPanel(bounds, Theme::PANEL_RADIUS);

  // Minus button
  if (hoverMinus) {
    DrawRectangleRounded(minusBounds,
                         Theme::RoundnessFor(minusBounds, BTN_RADIUS), 8,
                         Theme::PANEL_HOVER_BG);
  }
  Vector2 mc = {minusBounds.x + minusBounds.width * 0.5f,
                minusBounds.y + minusBounds.height * 0.5f};
  Color minusColor = hoverMinus ? Theme::ICON_HOVER : Theme::ICON_IDLE;
  DrawLineEx({mc.x - SYMBOL_HALF_LEN, mc.y}, {mc.x + SYMBOL_HALF_LEN, mc.y},
             SYMBOL_THICKNESS, minusColor);
  DrawCircleV({mc.x - SYMBOL_HALF_LEN, mc.y}, SYMBOL_THICKNESS * 0.5f,
              minusColor);
  DrawCircleV({mc.x + SYMBOL_HALF_LEN, mc.y}, SYMBOL_THICKNESS * 0.5f,
              minusColor);

  // Zoom percentage label
  if (hoverLabel) {
    DrawRectangleRounded(labelBounds,
                         Theme::RoundnessFor(labelBounds, BTN_RADIUS), 8,
                         Theme::PANEL_HOVER_BG);
  }
  const Font &font = AppFonts::UiMedium();
  std::string label = FormatZoomLabel(zoom);
  Vector2 textSize = MeasureTextEx(font, label.c_str(), ZOOM_FONT_SIZE, 0.0f);
  Vector2 textPos = {labelBounds.x + (labelBounds.width - textSize.x) * 0.5f,
                     labelBounds.y + (labelBounds.height - textSize.y) * 0.5f};
  DrawTextEx(font, label.c_str(), textPos, ZOOM_FONT_SIZE, 0.0f,
             Theme::PANEL_TEXT);

  // Plus button
  if (hoverPlus) {
    DrawRectangleRounded(plusBounds,
                         Theme::RoundnessFor(plusBounds, BTN_RADIUS), 8,
                         Theme::PANEL_HOVER_BG);
  }
  Vector2 pc = {plusBounds.x + plusBounds.width * 0.5f,
                plusBounds.y + plusBounds.height * 0.5f};
  Color plusColor = hoverPlus ? Theme::ICON_HOVER : Theme::ICON_IDLE;
  DrawLineEx({pc.x - SYMBOL_HALF_LEN, pc.y}, {pc.x + SYMBOL_HALF_LEN, pc.y},
             SYMBOL_THICKNESS, plusColor);
  DrawLineEx({pc.x, pc.y - SYMBOL_HALF_LEN}, {pc.x, pc.y + SYMBOL_HALF_LEN},
             SYMBOL_THICKNESS, plusColor);
  DrawCircleV({pc.x - SYMBOL_HALF_LEN, pc.y}, SYMBOL_THICKNESS * 0.5f,
              plusColor);
  DrawCircleV({pc.x + SYMBOL_HALF_LEN, pc.y}, SYMBOL_THICKNESS * 0.5f,
              plusColor);
  DrawCircleV({pc.x, pc.y - SYMBOL_HALF_LEN}, SYMBOL_THICKNESS * 0.5f,
              plusColor);
  DrawCircleV({pc.x, pc.y + SYMBOL_HALF_LEN}, SYMBOL_THICKNESS * 0.5f,
              plusColor);
}

bool ZoomIndicator::Contains(Vector2 point) const {
  return CheckCollisionPointRec(point, bounds);
}
