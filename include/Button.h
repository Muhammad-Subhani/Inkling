#pragma once
#include "./BoundedShape.h"
#include "./Theme.h"
#include <raylib.h>
#include <string>

class Button : public BoundedShape {
  Color color = {Theme::PANEL_BG.r, Theme::PANEL_BG.g, Theme::PANEL_BG.b, 0};
  Color hoverColor = Theme::PANEL_HOVER_BG;
  Color selectedColor = Theme::ACCENT_BG;

  // Icon colors
  Color iconIdleColor = Theme::ICON_IDLE;
  Color iconHoverColor = Theme::ICON_HOVER;
  Color iconActiveColor = Theme::ACCENT_ICON;

  // Shortcut label colors (opacity 0.65 inactive, 0.95 active)
  Color textIdleColor = {255, 255, 255, 166};
  Color textHoverColor = {255, 255, 255, 204};
  Color textActiveColor = {255, 255, 255, 242};

  int isPressed = 0;
  bool onHover = false;
  float roundness = 0.4545f; // 10px corner radius on 44px button
  float segment = 10;
  Texture2D icon{};
  std::string shortcut;
  std::string tooltip;

  float hoverProgress = 0.0f;  // 0.0f to 1.0f (120ms transition)
  float activeProgress = 0.0f; // 0.0f to 1.0f (120ms transition)

  using BoundedShape::BoundedShape;

public:
  Button(Vector2 pos, float width = 44, float height = 48);
  void ChangeIsPressedStatus(int val);
  void Draw() const override;
  void isHovered(Vector2 mousePos);
  Vector2 GetOrigin() const;
  void setOrigin(Vector2 pos);
  float getheight() const;
  float getWitdh() const;
  void SetIcon(Texture2D iconTexture);
  void SetShortcut(const std::string &s);
  void SetTooltip(const std::string &t);
  const std::string &GetShortcut() const;
  const std::string &GetTooltip() const;
  bool IsHovered() const;
};
