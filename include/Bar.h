#pragma once
#include "./BoundedShape.h"
#include "./Button.h"
#include "./Theme.h"
#include <memory>
#include <raylib.h>
#include <vector>

namespace ToolbarConfig {
// =========================================================================
// Toolbar Sizing & Layout Configuration (CSS-like Design Tokens)
// Tweak these variables to adjust sizing, spacing, positioning, and opacity:
// =========================================================================

// --tool-btn-size: Button width and height (42px)
constexpr float TOOL_BTN_SIZE = 42.0f;
constexpr float BUTTON_SIZE = TOOL_BTN_SIZE; // alias

// --tool-btn-radius: Button corner border-radius (10px)
constexpr float TOOL_BTN_RADIUS = 10.0f;
constexpr float BUTTON_RADIUS = TOOL_BTN_RADIUS; // alias

// --tool-gap: Gap between buttons (6px)
constexpr float TOOL_GAP = 6.0f;
constexpr float BUTTON_GAP = TOOL_GAP; // alias

// Extra gap after Select (index 1) for the horizontal divider
constexpr float TOOL_DIVIDER_EXTRA = 10.0f;

// --toolbar-padding: Toolbar container padding (8px)
constexpr float TOOLBAR_PADDING = 8.0f;

// --toolbar-radius: Toolbar container border-radius (14px)
constexpr float TOOLBAR_RADIUS = Theme::PANEL_RADIUS;

// --toolbar-left: Toolbar left offset from window edge (22px)
constexpr float TOOLBAR_LEFT = Theme::EDGE_MARGIN;

// --tool-icon-size: Icon size inside button (20px)
constexpr float TOOL_ICON_SIZE = 20.0f;
constexpr float ICON_SIZE = TOOL_ICON_SIZE; // alias

// --tool-icon-offset-y: translateY(-2px) to guarantee no collision with
// shortcut label
constexpr float TOOL_ICON_OFFSET_Y = -2.0f;

// --tool-label-size: Shortcut label font size (10.5px)
constexpr float TOOL_LABEL_SIZE = 10.5f;
constexpr float FONT_SIZE = TOOL_LABEL_SIZE; // alias

// --tool-label-bottom: Label absolute bottom offset (3px)
constexpr float TOOL_LABEL_BOTTOM = 3.0f;

// --tool-label-right: Label absolute right offset (5px)
constexpr float TOOL_LABEL_RIGHT = 5.0f;

// --tool-label-opacity-inactive: Shortcut label opacity on inactive buttons
// (0.65)
constexpr float TOOL_LABEL_OPACITY_INACTIVE = 0.65f;

// --tool-label-opacity-active: Shortcut label opacity on active button (0.95)
constexpr float TOOL_LABEL_OPACITY_ACTIVE = 0.95f;

// --top-bar-height: Height of top status/selection bar for vertical centering
// (0.0f if none)
constexpr float TOP_BAR_HEIGHT = 0.0f;
constexpr float STATUS_BAR_HEIGHT = TOP_BAR_HEIGHT; // alias

// --transition-time: Smooth hover/active transition duration (120ms)
constexpr float TRANSITION_TIME = 0.120f;

// Shared panel styling for screen-space UI panels
constexpr Color PANEL_BG = Theme::PANEL_BG;
constexpr Color PANEL_TEXT = Theme::PANEL_TEXT;
constexpr float PANEL_ROUNDNESS = 0.2f;
constexpr int PANEL_ROUND_SEGMENTS = Theme::PANEL_SEGMENTS;
} // namespace ToolbarConfig

class Bar : public BoundedShape {
  Color barcolor = Theme::PANEL_BG;
  Color borderColor = Theme::PANEL_BORDER;
  Color shadowColor = Theme::PANEL_SHADOW;
  std::vector<std::unique_ptr<Button>> allButtons;
  float roundness = 0.4667f;
  float segment = 12;
  int pressed = 2;
  void LayoutUpdate();
  void SetWhichButtonPressed();

public:
  Bar(Vector2 pos,
      float width = 2 * ToolbarConfig::TOOLBAR_PADDING +
                    ToolbarConfig::TOOL_BTN_SIZE,
      float height = 0);
  void Draw() const override;
  void Add(std::unique_ptr<Button> S);
  bool UpdateState(Vector2 mouse); 
  // void UpdateState(Vector2 mouse);
  void SelectAbutton(Vector2 mouse);
  void ChangePressed(int val) {
    pressed = val;
    SetWhichButtonPressed();
  };
  void SetPosition(Vector2 pos);
  Vector2 GetOrigin() const;
  Vector2 GetDimension() const;
  int GetPressed() const { return pressed; }
};
