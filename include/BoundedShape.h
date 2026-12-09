#pragma once
#include "Shape.h"
#include <raylib.h>
#include <vector>
class BoundedShape : public Shape {
public:
  BoundedShape(Vector2 a, Vector2 b);
  void DrawMiniMap(float miniZoom, Color fillColor) const override;
  void SetCorners(Vector2 a, Vector2 b);
  Rectangle GetBounds() const override;
  bool ClickedInBody(Vector2 p) const override;
  void MoveElement(Vector2 p) override;
  void SetBounds(Rectangle rect) override;
  // just place holder means nothing here
  // actually accounted incase of the STROKE
  void BeginResize() override {};
  Rectangle GetVisualBounds() const override;
  void ChangeCenterOfShape(Vector2 nCenter) override;

protected:
  Rectangle bound;
  bool Contains(Vector2 p, float range) const override;
};
