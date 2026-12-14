#pragma once
#include "Shape.h"
#include <raylib.h>
#include <vector>
class Stroke : public Shape {
public:
  Stroke() {}
  Stroke(std::vector<Vector2> &pts) : points(pts) {}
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
  std::vector<Vector2> GetStrokePoints() const { return points; }
  void SetStrokePoints(std::vector<Vector2> &p) { points = p; }

private:
  std::vector<Vector2> points;
  Rectangle Bound;
  std::vector<Vector2> original;
  Rectangle originalBounds{};
};
