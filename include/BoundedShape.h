#pragma once
#include "Shape.h"
#include <raylib.h>
#include <vector>
class BoundedShape : public Shape {
public:
  BoundedShape(Vector2 a, Vector2 b);
  void SetCorners(Vector2 a, Vector2 b);
  Rectangle GetBounds() const override;
  bool ClickedInBody(Vector2 p) const override;
  void MoveElement(Vector2 p) override;
  void Resize(Vector2 p) override;
  bool CheckIsVertexClicked(Vector2 p, float range) override;
  void SetAllCorners() override;
  int GetOppositeCorner(int val);
  bool CheckIsSideClicked(Vector2 p, float range) override;
  bool checkSlope(Vector2 A, Vector2 B, Vector2 P, float range) override;

protected:
  Rectangle bound;
  bool Contains(Vector2 p, float range) const override;
};
