#pragma once
#include "Shape.h"
#include <raylib.h>
#include <vector>
class Stroke : public Shape {
public:
  void AddPoint(Vector2 p);
  void Draw() const override;
  void DrawMiniMap(float miniZoom, Color fillColor) const override;
  bool Contains(Vector2 p, float range) const override;
  bool ClickedInBody(Vector2 p) const override;
  Rectangle GetBounds() const override;
  void MoveElement(Vector2 p) override;
  void SetBounds(Rectangle rect) override;
  void BeginResize() override;
  Rectangle GetVisualBounds() const override;
  void ChangeCenterOfShape(Vector2 nCenter) override;

private:
  std::vector<Vector2> points;
  Color color = WHITE;
  float thickness = 2;
  Rectangle Bound;
  std::vector<Vector2> original;
  Rectangle originalBounds{};
};
