#include "../include/Stroke.h"
#include <algorithm>
#include <cstddef>
#include <raylib.h>
#include <regex>
#include <vector>

void Stroke::DrawMiniMap(float miniZoom, Color fillColor) const {
  if (points.empty())
    return;
  Rectangle temp = GetBounds();
  Vector2 center = {temp.x + temp.width * 0.5f, temp.y + temp.height * 0.5f};
  float t = std::max(thickness, 2.0f / std::max(miniZoom, 1e-4f));

  if (points.size() == 1) {
    Vector2 p = (angle != 0.0f) ? Rotate(points[0], center, angle) : points[0];
    DrawCircleV(p, t * 0.5f, fillColor);
    return;
  }

  size_t step = std::max<size_t>(1, points.size() / 48);
  Vector2 prev = (angle != 0.0f) ? Rotate(points[0], center, angle) : points[0];
  DrawCircleV(prev, t * 0.5f, fillColor);
  for (size_t i = step; i < points.size(); i += step) {
    Vector2 cur = (angle != 0.0f) ? Rotate(points[i], center, angle) : points[i];
    DrawLineEx(prev, cur, t, fillColor);
    DrawCircleV(cur, t * 0.5f, fillColor);
    prev = cur;
  }
  if ((points.size() - 1) % step != 0) {
    Vector2 last = (angle != 0.0f) ? Rotate(points.back(), center, angle)
                                   : points.back();
    DrawLineEx(prev, last, t, fillColor);
    DrawCircleV(last, t * 0.5f, fillColor);
  }
}
void Stroke::AddPoint(Vector2 p) {
  if (points.size() >= 1) {
    if (GetDistance(points[points.size() - 1], p) < 3)
      return;
  }
  points.push_back(p);
}
void Stroke::Draw() const {
  if (points.size() == 0)
    return;
  Rectangle temp = GetBounds();
  Vector2 center = {temp.x + temp.width / 2, temp.y + temp.height / 2};
  std::vector<Vector2> CopyPoints = points;
  for (size_t i = 0; i < CopyPoints.size(); i++) {
    CopyPoints[i] = Rotate(CopyPoints[i], {center.x, center.y}, angle);
  }
  if (CopyPoints.size() == 1) {
    DrawCircleV(CopyPoints[0], thickness / 2.0f, color);
  } else if (CopyPoints.size() == 2) {
    DrawLineEx(CopyPoints[0], CopyPoints[1], thickness, color);
    DrawCircleV(CopyPoints[0], thickness * 0.5f, color);
    DrawCircleV(CopyPoints[1], thickness * 0.5f, color);
  } else {
    Vector2 firstPt = CopyPoints.front();
    Vector2 lastPt = CopyPoints.back();
    CopyPoints.insert(CopyPoints.begin(), CopyPoints[0]);
    CopyPoints.push_back(CopyPoints[CopyPoints.size() - 1]);
    DrawSplineCatmullRom(CopyPoints.data(), CopyPoints.size(), thickness,
                         color);
    DrawCircleV(firstPt, thickness * 0.5f, color);
    DrawCircleV(lastPt, thickness * 0.5f, color);
  }
}
bool Stroke::Contains(Vector2 P, float range) const {
  Rectangle temp = GetBounds();
  Vector2 center = {temp.x + temp.width / 2, temp.y + temp.height / 2};
  Vector2 p = P;
  if (angle != 0) {
    p = Rotate(P, {center.x, center.y}, -angle);
  }
  float tol = thickness / 2.0f + 4.0f;
  if (points.size() == 1)
    return CheckCollisionPointCircle(p, points[0], tol);
  for (size_t i = 1; i < points.size(); i++) {
    if (CheckCollisionPointLine(p, points[i - 1], points[i], int(tol)))
      return true;
  }
  return false;
}
void Stroke::BeginResize() {
  original = points;
  originalBounds = GetBounds();
}
Rectangle Stroke::GetBounds() const {
  if (points.empty())
    return {0, 0, 0, 0};
  float minX = points[0].x, maxX = points[0].x;
  float minY = points[0].y, maxY = points[0].y;
  for (const Vector2 &p : points) {
    if (p.x < minX)
      minX = p.x;
    if (p.x > maxX)
      maxX = p.x;
    if (p.y < minY)
      minY = p.y;
    if (p.y > maxY)
      maxY = p.y;
  }
  return {minX, minY, maxX - minX, maxY - minY};
}
bool Stroke::ClickedInBody(Vector2 P) const {
  Rectangle temp = GetBounds();
  Vector2 center = {temp.x + temp.width / 2, temp.y + temp.height / 2};
  Vector2 p = P;
  if (angle != 0) {
    p = Rotate(P, {center.x, center.y}, -angle);
  }
  return (p.x >= temp.x && p.x <= temp.x + temp.width && p.y >= temp.y &&
          p.y <= temp.y + temp.height);
  // return Contains(p, 0.0f);
}
void Stroke::MoveElement(Vector2 p) {
  Rectangle temp = GetBounds();
  // one thing to make sure that you are not using auto here
  // auto makes the copy so you are actusally not changing the actaull point use
  // referenece
  for (Vector2 &point : points) {
    Vector2 diff = {point.x - temp.x, point.y - temp.y};
    point.x = p.x + diff.x;
    point.y = p.y + diff.y;
  }
}
// whats the logics here is that the point consider any of stroke
// it maintains its ratio % according to its height or width
// so %Vector { point.x - startOfRect / width , point.y - startOfRect / height }
// now incase of new incoming rectangle
// new ==> {newRect.x + %Vector.x * newRect.Width , newRect.y + %Vector *
// newRect.Height } since the coming rectangle is can also has the negative
// height or width you need not to worry about the flipping
void Stroke::SetBounds(Rectangle rect) {
  // float x1 = rect.x + rect.width;
  // float y1 = rect.y + rect.height;
  // rect.x = fminf(rect.x, x1);
  // rect.y = fminf(rect.y, y1);
  for (size_t i = 0; i < points.size(); i++) {
    float tx = originalBounds.width != 0
                   ? (original[i].x - originalBounds.x) / originalBounds.width
                   : 0.0f;
    float ty = originalBounds.height != 0
                   ? (original[i].y - originalBounds.y) / originalBounds.height
                   : 0.0f;
    // this step will invert the stroke
    Vector2 Npos = {rect.x + tx * rect.width, rect.y + ty * rect.height};
    // without this step the stroke will be inverted at their original
    // rectangles place and you cant go past bounds and you will feel like
    // mirrorring this will add the width or height +ve so that tehy can go in
    // the other quadrant
    // if (rect.width < 0)
    //   Npos.x += -rect.width;
    // if (rect.height < 0)
    //   Npos.y += -rect.height;
    points[i] = Npos;
  }
}
Rectangle Stroke::GetVisualBounds() const {
  Rectangle bound = GetBounds();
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
void Stroke::ChangeCenterOfShape(Vector2 nCenter) {
  Rectangle bound = GetBounds();
  Vector2 PrevCenter = {bound.x + bound.width / 2, bound.y + bound.height / 2};
  Vector2 radii = {PrevCenter.x - bound.x, PrevCenter.y - bound.y};
  // changing the new x , y
  bound.x = nCenter.x - radii.x;
  bound.y = nCenter.y - radii.y;
  MoveElement({bound.x, bound.y});
}
