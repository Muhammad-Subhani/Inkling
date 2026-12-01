#include "../include/BoundedShape.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <raylib.h>
BoundedShape::BoundedShape(Vector2 a, Vector2 b) {
  BoundedShape::SetCorners(a, b);
}

void BoundedShape::SetCorners(Vector2 a, Vector2 b) {
  bound = {std::min(a.x, b.x), std::min(a.y, b.y), std::fabs(b.x - a.x),
           std::fabs(b.y - a.y)};
}
void BoundedShape::SetBounds(Rectangle r) {
  float x1 = r.x + r.width, y1 = r.y + r.height;
  bound = {fminf(r.x, x1), fminf(r.y, y1), fabsf(r.width), fabsf(r.height)};
}
bool BoundedShape::Contains(Vector2 p, float range) const {
  float centerX = bound.x + bound.width / 2;
  float centerY = bound.y + bound.height / 2;
  float dx = std::abs(p.x - centerX);
  float dy = std::abs(p.y - centerY);
  bool XCorner =
      std::abs(dx - bound.width / 2) <= range && dy <= range + bound.height / 2;
  bool YEdges =
      std::abs(dy - bound.height / 2) <= range && dx <= range + bound.width / 2;
  // return CheckCollisionPointRec(p, bound);
  return XCorner || YEdges;
}
Rectangle BoundedShape::GetBounds() const {
  Rectangle r = bound;
  if (r.width < 0) {
    r.x += r.width;
    r.width = -r.width;
  }
  if (r.height < 0) {
    r.y += r.height;
    r.height = -r.height;
  }
  return r;
}
bool BoundedShape::ClickedInBody(Vector2 p) const {
  return (p.x > bound.x && p.x < bound.x + bound.width && p.y > bound.y &&
          p.y < bound.y + bound.height);
}
void BoundedShape::MoveElement(Vector2 p) {
  bound.x = p.x;
  bound.y = p.y;
}
