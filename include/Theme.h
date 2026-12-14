#pragma once
#include <algorithm>
#include <raylib.h>

namespace Theme {
// Global canvas & dot grid
constexpr Color CANVAS_BG = {18, 18, 20, 255};          // #121214
constexpr Color DOT_GRID_COLOR = {44, 44, 48, 255};     // subtle world dots
constexpr float DOT_GRID_BASE_SPACING = 28.0f;          // world units

// Floating panel surface tokens (shared across logo, toolbar, minimap, undo/redo, zoom)
constexpr Color PANEL_BG = {27, 26, 31, 255};           // #1b1a1f
constexpr Color PANEL_BORDER = {43, 42, 47, 255};       // #2b2a2f
constexpr Color PANEL_SHADOW = {0, 0, 0, 55};
constexpr Color PANEL_SEPARATOR = {50, 49, 56, 255};
constexpr Color PANEL_TEXT = {240, 239, 244, 255};      // #f0eff4
constexpr Color PANEL_TEXT_MUTED = {142, 141, 150, 255}; // #8e8d96
constexpr Color PANEL_HOVER_BG = {255, 255, 255, 18};
constexpr float PANEL_RADIUS = 14.0f;
constexpr float EDGE_MARGIN = 22.0f;
constexpr int PANEL_SEGMENTS = 12;

// Accent purple/indigo tokens
constexpr Color ACCENT_BG = {59, 56, 111, 255};         // #3b386f
constexpr Color ACCENT_HOVER_BG = {70, 67, 130, 255};
constexpr Color ACCENT_STROKE = {154, 148, 242, 255};   // #9a94f2
constexpr Color ACCENT_ICON = {236, 234, 252, 255};

// Icon / control states
constexpr Color ICON_IDLE = {210, 210, 216, 255};
constexpr Color ICON_HOVER = {255, 255, 255, 255};
constexpr Color ICON_DISABLED = {92, 91, 100, 255};

// Hint text tokens
constexpr Color HINT_TEXT_MUTED = {142, 141, 148, 255};
constexpr Color HINT_TEXT_STRONG = {206, 205, 210, 255};

// Minimap tokens
constexpr Color MINIMAP_SHAPE_FILL = {67, 66, 82, 255}; // #434252
constexpr Color MINIMAP_VIEWPORT_FILL = {138, 133, 214, 18};
constexpr Color MINIMAP_VIEWPORT_BORDER = {138, 133, 214, 255};

// Canvas selection & marquee tokens
constexpr Color SELECTION_STROKE = {154, 148, 242, 255};
constexpr Color MARQUEE_BORDER = {154, 148, 242, 230};
constexpr Color MARQUEE_FILL = {154, 148, 242, 22};

inline float RoundnessFor(Rectangle r, float radius = PANEL_RADIUS) {
  float minDim = std::min(r.width, r.height);
  if (minDim <= 0.0f)
    return 0.0f;
  return std::clamp(radius / (minDim * 0.5f), 0.0f, 1.0f);
}

inline void DrawFloatingPanel(Rectangle r, float radius = PANEL_RADIUS) {
  float roundness = RoundnessFor(r, radius);
  Rectangle shadowRec = {r.x - 1.0f, r.y + 3.0f, r.width + 2.0f,
                         r.height + 4.0f};
  DrawRectangleRounded(shadowRec, roundness, PANEL_SEGMENTS, PANEL_SHADOW);
  DrawRectangleRounded(r, roundness, PANEL_SEGMENTS, PANEL_BG);
  DrawRectangleRoundedLinesEx(r, roundness, PANEL_SEGMENTS, 1.0f, PANEL_BORDER);
}
} // namespace Theme
