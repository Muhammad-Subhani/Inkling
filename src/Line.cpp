#include "../include/Line.h"
#include <algorithm>
#include <cmath>

Vector2 Line::Center() const {
  Rectangle r = GetBounds();
  return {r.x + r.width / 2, r.y + r.height / 2};
}

void Line::Draw() const {
  Vector2 c = Center();
  Vector2 pa = Rotate(a_, c, angle);
  Vector2 pb = Rotate(b_, c, angle);
  DrawLineEx(pa, pb, thickness, color);
  float capR = thickness * 0.5f;
  DrawCircleV(pa, capR, color);
  DrawCircleV(pb, capR, color);
}

void Line::DrawMiniMap(float miniZoom, Color fillColor) const {
  Vector2 c = Center();
  Vector2 pa = Rotate(a_, c, angle);
  Vector2 pb = Rotate(b_, c, angle);
  float t = std::max(thickness, 3.0f / std::max(miniZoom, 1e-4f));
  DrawLineEx(pa, pb, t, fillColor);
  DrawCircleV(pa, t * 0.5f, fillColor);
  DrawCircleV(pb, t * 0.5f, fillColor);
}

bool Line::Contains(Vector2 p, float range) const {
  Vector2 q = p;
  if (angle != 0)
    q = Rotate(p, Center(), -angle);
  int threshold = (int)std::ceil(thickness / 2.0f + std::max(range, 4.0f));
  return CheckCollisionPointLine(q, a_, b_, threshold);
}

bool Line::ClickedInBody(Vector2 p) const { return Contains(p, 0.0f); }

// unrotated box; the selection frame rotates it by `angle`
Rectangle Line::GetBounds() const {
  return {std::min(a_.x, b_.x), std::min(a_.y, b_.y), std::fabs(b_.x - a_.x),
          std::fabs(b_.y - a_.y)};
}

// box around the rotated endpoints
Rectangle Line::GetVisualBounds() const {
  Vector2 c = Center();
  Vector2 pa = Rotate(a_, c, angle), pb = Rotate(b_, c, angle);
  return {std::min(pa.x, pb.x), std::min(pa.y, pb.y), std::fabs(pb.x - pa.x),
          std::fabs(pb.y - pa.y)};
}

// p is where the bounds' top-left should go
void Line::MoveElement(Vector2 topLeft) {
  Rectangle r = GetBounds();
  Vector2 d = {topLeft.x - r.x, topLeft.y - r.y};
  a_.x += d.x;
  a_.y += d.y;
  b_.x += d.x;
  b_.y += d.y;
}

void Line::ChangeCenterOfShape(Vector2 nCenter) {
  Vector2 c = Center();
  Vector2 d = {nCenter.x - c.x, nCenter.y - c.y};
  a_.x += d.x;
  a_.y += d.y;
  b_.x += d.x;
  b_.y += d.y;
}

void Line::BeginResize() {
  origA_ = a_;
  origB_ = b_;
  origBounds_ = GetBounds();
}

// rect may have negative width/height (flip), same contract as Stroke::SetBounds
void Line::SetBounds(Rectangle r) {
  auto map = [&](Vector2 p) {
    float tx = origBounds_.width != 0 ? (p.x - origBounds_.x) / origBounds_.width : 0.0f;
    float ty = origBounds_.height != 0 ? (p.y - origBounds_.y) / origBounds_.height : 0.0f;
    return Vector2{r.x + tx * r.width, r.y + ty * r.height};
  };
  a_ = map(origA_);
  b_ = map(origB_);
}