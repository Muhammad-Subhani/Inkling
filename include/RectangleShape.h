#pragma once
#include "./BoundedShape.h"
#include <raylib.h>
class RecatngleShape : public BoundedShape {
public:
  using BoundedShape::BoundedShape;
  void Draw() const override;
  void DrawMiniMap(float miniZoom, Color fillColor) const override;
  bool CanFill() const override { return true; }
  bool Contains(Vector2 p, float range) const override;
};
