#pragma once
#include "Shape.h"
#include <raylib.h>
#include <vector>
class Stroke : public Shape {
public:
  void AddPoint(Vector2 p);
  void Draw() const override;
  bool Contains(Vector2 p, float range) const override;
  bool ClickedInBody(Vector2 p) const override;
  Rectangle GetBounds() const override;
  void MoveElement(Vector2 p) override;
  void Resize(Vector2 p) override {}
  bool CheckIsVertexClicked(Vector2 p, float range) override { return true; }
  void SetAllCorners() override {}
  bool CheckIsSideClicked(Vector2 p, float range) override { return true; }
  bool checkSlope(Vector2 A, Vector2 B, Vector2 P, float range) override {
    return true;
  }

private:
  std::vector<Vector2> points;
  Color color = WHITE;
  float thickness = 2;
  Rectangle Bound;
};
