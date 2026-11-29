#include "../include/RectangleShape.h"
#include <cstdlib>
#include <raylib.h>
void RecatngleShape::Draw() const {
  DrawRectangleLinesEx(bound, thickness, color);
}
bool RecatngleShape::Contains(Vector2 p, float range) const {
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
