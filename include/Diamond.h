#pragma once
#include "BoundedShape.h"
#include <memory>
#include <raylib.h>
class Diamond : public BoundedShape {
public:
  using BoundedShape::BoundedShape;
  void Draw() const override;
  void DrawMiniMap(float miniZoom, Color fillColor) const override;
  bool Contains(Vector2 p, float range) const override;
  bool ClickedInBody(Vector2 p) const override;
  std::unique_ptr<Shape> Clone() const override {
    return std::make_unique<Diamond>(*this);
  }
};
// #pragma once
// #include "BoundedShape.h"
// #include <raylib.h>
// class Diamond : public BoundedShape {
// public:
//   using BoundedShape::BoundedShape;
//   void Draw() const override;
//   void DrawMiniMap(float miniZoom, Color fillColor) const override;
//   bool Contains(Vector2 p, float range) const override;
//   bool ClickedInBody(Vector2 p) const override;
// };
