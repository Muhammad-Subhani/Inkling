#include "../include/BoundedShape.h"
#include "rlgl.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <raylib.h>
#include <vector>
BoundedShape::BoundedShape(Vector2 a, Vector2 b) {
  BoundedShape::SetCorners(a, b);
}

void BoundedShape::DrawMiniMap(float /*miniZoom*/, Color fillColor) const {
  Rectangle r = GetBounds();
  if (r.width <= 0.0f || r.height <= 0.0f)
    return;
  Vector2 c = {r.x + r.width * 0.5f, r.y + r.height * 0.5f};
  rlPushMatrix();
  rlTranslatef(c.x, c.y, 0.0f);
  rlRotatef(angle, 0.0f, 0.0f, 1.0f);
  DrawRectangleRec({-r.width * 0.5f, -r.height * 0.5f, r.width, r.height},
                   fillColor);
  rlPopMatrix();
}

void BoundedShape::SetCorners(Vector2 a, Vector2 b) {
  bound = {std::min(a.x, b.x), std::min(a.y, b.y), std::fabs(b.x - a.x),
           std::fabs(b.y - a.y)};
}
void BoundedShape::SetBounds(Rectangle r) {
  float x1 = r.x + r.width, y1 = r.y + r.height;
  bound = {fminf(r.x, x1), fminf(r.y, y1), fabsf(r.width), fabsf(r.height)};
}
bool BoundedShape::Contains(Vector2 P, float range) const {
  Vector2 p = P;
  float centerX = bound.x + bound.width / 2;
  float centerY = bound.y + bound.height / 2;
  if (angle != 0) {
    p = Rotate(P, {centerX, centerY}, -angle);
  }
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
bool BoundedShape::ClickedInBody(Vector2 P) const {
  Vector2 p = P;
  float centerX = bound.x + bound.width / 2;
  float centerY = bound.y + bound.height / 2;
  if (angle != 0) {
    p = Rotate(P, {centerX, centerY}, -angle);
  }
  return (p.x > bound.x && p.x < bound.x + bound.width && p.y > bound.y &&
          p.y < bound.y + bound.height);
}
void BoundedShape::MoveElement(Vector2 p) {
  bound.x = p.x;
  bound.y = p.y;
}
Rectangle BoundedShape::GetVisualBounds() const {
  Vector2 TopLeft = {bound.x, bound.y};
  Vector2 TopRight = {bound.x + bound.width, bound.y};
  Vector2 DownLeft = {bound.x, bound.y + bound.height};
  Vector2 DownRight = {bound.x + bound.width, bound.y + bound.height};
  Vector2 center = {bound.x + bound.width / 2, bound.y + bound.height / 2};
  std::vector<Vector2> corners = {TopLeft, TopRight, DownLeft, DownRight};
  // now rotate all of them
  for (auto &C : corners) {
    C = Rotate(C, center, angle);
  }
  // find the minx y max x y
  float minX = corners[0].x, maxX = corners[0].x;
  float minY = corners[0].y, maxY = corners[0].y;
  // now find them by looping
  for (auto &C : corners) {
    if (C.x < minX)
      minX = C.x;
    if (C.x > maxX)
      maxX = C.x;
    if (C.y < minY)
      minY = C.y;
    if (C.y > maxY)
      maxY = C.y;
  }
  return {minX, minY, maxX - minX, maxY - minY};
}
void BoundedShape::ChangeCenterOfShape(Vector2 nCenter) {
  Vector2 PrevCenter = {bound.x + bound.width / 2, bound.y + bound.height / 2};
  Vector2 radii = {PrevCenter.x - bound.x, PrevCenter.y - bound.y};
  // changing the new x , y
  bound.x = nCenter.x - radii.x;
  bound.y = nCenter.y - radii.y;
}
