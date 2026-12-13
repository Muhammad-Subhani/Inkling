#pragma once
#include "BoundedShape.h"
#include <raylib.h>
class Diamond : public BoundedShape {
public:
  using BoundedShape::BoundedShape;
  void Draw() const override;
  void DrawMiniMap(float miniZoom, Color fillColor) const override;
  bool CanFill() const override { return true; }
  bool Contains(Vector2 p, float range) const override;
  bool ClickedInBody(Vector2 p) const override;
};
