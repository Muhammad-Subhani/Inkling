#pragma once
#include <raylib.h>

class ZoomIndicator {
  Rectangle bounds{};
  Rectangle minusBounds{};
  Rectangle labelBounds{};
  Rectangle plusBounds{};
  bool hoverMinus = false;
  bool hoverLabel = false;
  bool hoverPlus = false;

public:
  void UpdateLayout(float zoom);
  void UpdateHover(Vector2 mouse);
  bool HandleClick(Vector2 mouse, float &zoom, float minZoom, float maxZoom);
  void Draw(float zoom) const;
  bool Contains(Vector2 point) const;
  bool IsAnyButtonHovered() const {
    return hoverMinus || hoverLabel || hoverPlus;
  }
};
