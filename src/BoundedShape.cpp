#include "../include/BoundedShape.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <raylib.h>
BoundedShape::BoundedShape(Vector2 a, Vector2 b) {
  BoundedShape::SetCorners(a, b);
}
void BoundedShape::SetAllCorners() {
  // top left / origin
  allCorners[0] = {bound.x, bound.y};
  // top right
  allCorners[1] = {bound.x + bound.width, bound.y};
  // bottom left
  allCorners[2] = {bound.x, bound.y + bound.height};
  // bottom right
  allCorners[3] = {bound.x + bound.width, bound.y + bound.height};
}
void BoundedShape::SetCorners(Vector2 a, Vector2 b) {
  bound = {std::min(a.x, b.x), std::min(a.y, b.y), std::fabs(b.x - a.x),
           std::fabs(b.y - a.y)};
  SetAllCorners();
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
  SetAllCorners();
}
bool BoundedShape::CheckIsVertexClicked(Vector2 p, float range) {

  for (size_t i = 0; i < allCorners.size(); i++) {
    float dx = std::pow(p.x - allCorners[i].x, 2);
    float dy = std::pow(p.y - allCorners[i].y, 2);
    float distance = std::sqrt(dx + dy);
    if (distance <= range) {
      anchor = allCorners[GetOppositeCorner(i)];
      return true;
    }
  }
  cornerGrabbed = -1;
  anchor = {0, 0};
  return false;
}
bool BoundedShape::checkSlope(Vector2 A, Vector2 B, Vector2 P, float range) {
  // (x2-x1)*(y3-y1) - (y2-y1)*(x3-x1) == 0 if point lies on LINE
  // HERE A (x1, y1 ) B (x2 , y2 ) P (x3 , y3 )
  float ABS = std::abs((B.x - A.x) * (P.y - A.y) - (B.y - A.y) * (P.x - A.x));
  float distance = std::sqrt(std::pow(B.x - A.x, 2) + std::pow(B.y - A.y, 2));
  return (ABS / distance) <= range;
}
bool BoundedShape::CheckIsSideClicked(Vector2 p, float range) {
  if ((p.x == allCorners[0].x && p.y == allCorners[0].y) ||
      (p.x == allCorners[0].x && p.y == allCorners[1].y) ||
      (p.x == allCorners[2].x && p.y == allCorners[2].y) ||
      (p.x == allCorners[3].x && p.y == allCorners[3].y)) {
    SideGrabbed = -1;
    return false;
  }
  if (checkSlope(allCorners[0], allCorners[1], p, range)) {
    anchor = allCorners[2];
    SideGrabbed = 1;
    return true;
  } else if (checkSlope(allCorners[2], allCorners[3], p, range)) {
    anchor = allCorners[0];
    SideGrabbed = 4;
    return true;
  } else if (checkSlope(allCorners[0], allCorners[2], p, range)) {
    anchor = allCorners[1];
    SideGrabbed = 2;
    return true;
  } else if (checkSlope(allCorners[1], allCorners[3], p, range)) {
    anchor = allCorners[0];
    SideGrabbed = 3;
    return true;
  } else {
    anchor = {0, 0};
    SideGrabbed = -1;
    return false;
  }
}
int BoundedShape::GetOppositeCorner(int val) {
  switch (val) {
  case 0:
    return 3;
  case 1:
    return 2;
  case 2:
    return 1;
  case 3:
    return 0;
  }
  return -1;
}
void BoundedShape::Resize(Vector2 p) {
  if (cornerGrabbed != -1) {
    bound.x = std::min(p.x, anchor.x);
    bound.y = std::min(p.y, anchor.y);

    bound.width = std::abs(p.x - anchor.x);
    bound.height = std::abs(p.y - anchor.y);
  } else if (SideGrabbed != -1) {
    if (SideGrabbed == 2 || SideGrabbed == 3) {
      bound.width = std::abs(anchor.x - p.x);
      bound.x = std::min(anchor.x, p.x);
    } else if (SideGrabbed == 1 || SideGrabbed == 4) {
      bound.height = std::abs(anchor.y - p.y);
      bound.y = std::min(anchor.y, p.y);
    }
  }
  SetAllCorners();
}
