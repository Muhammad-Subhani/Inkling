#include "../include/Diamond.h"
#include <cmath>
#include <raylib.h>

void Diamond::DrawMiniMap(float /*miniZoom*/, Color fillColor) const {
  if (bound.width <= 0.0f || bound.height <= 0.0f)
    return;
  float cx = bound.x + bound.width * 0.5f;
  float cy = bound.y + bound.height * 0.5f;
  Vector2 c = {cx, cy};
  Vector2 top = Rotate({cx, bound.y}, c, angle);
  Vector2 left = Rotate({bound.x, cy}, c, angle);
  Vector2 bottom = Rotate({cx, bound.y + bound.height}, c, angle);
  Vector2 right = Rotate({bound.x + bound.width, cy}, c, angle);
  DrawTriangle(top, left, bottom, fillColor);
  DrawTriangle(top, bottom, right, fillColor);
}
void Diamond::Draw() const {
  float cx = bound.x + bound.width / 2;
  float cy = bound.y + bound.height / 2;
  Vector2 top = Rotate({cx, bound.y}, {cx, cy}, angle);
  Vector2 right = Rotate({bound.x + bound.width, cy}, {cx, cy}, angle);
  Vector2 left = Rotate({bound.x, cy}, {cx, cy}, angle);
  Vector2 down = Rotate({cx, bound.height + bound.y}, {cx, cy}, angle);

  Color bodyFill = {color.r, color.g, color.b, 18};
  DrawTriangle(top, left, down, bodyFill);
  DrawTriangle(top, down, right, bodyFill);

  DrawLineEx(top, right, thickness, color);
  DrawLineEx(right, down, thickness, color);
  DrawLineEx(down, left, thickness, color);
  DrawLineEx(left, top, thickness, color);

  float capR = thickness * 0.5f;
  DrawCircleV(top, capR, color);
  DrawCircleV(right, capR, color);
  DrawCircleV(down, capR, color);
  DrawCircleV(left, capR, color);
}
bool Diamond::Contains(Vector2 P, float range) const {
  // here using the rhombus formulae
  // |x-h|/rx + |y-k|/ry <=1
  Vector2 p = P;
  float radiiX = bound.width / 2.0;
  float radiiY = bound.height / 2.0;
  float centerX = bound.x + radiiX;
  float centerY = bound.y + radiiY;
  if (angle != 0) {
    p = Rotate(P, {centerX, centerY}, -angle);
  }
  if (centerX == p.x && centerY == p.y)
    return true;
  float rawDx = p.x - centerX;
  float rawDy = p.y - centerY;
  float DistanceOfClickFromCenter =
      sqrt(std::pow(rawDx, 2) + std::pow(rawDy, 2));
  float rhombusFormula =
      (std::abs(p.x - centerX)) / radiiX + (std::abs(p.y - centerY)) / radiiY;
  float D = (DistanceOfClickFromCenter / std::sqrt(rhombusFormula));
  return std::abs(D - DistanceOfClickFromCenter) <= range;
}
bool Diamond::ClickedInBody(Vector2 P) const {
  Vector2 p = P;
  float centerX = bound.x + bound.width / 2;
  float centerY = bound.y + bound.height / 2;
  if (angle != 0) {
    p = Rotate(P, {centerX, centerY}, -angle);
  }
  float radiiX = bound.width / 2.0;
  float radiiY = bound.height / 2.0;
  float dx = std::fabs(p.x - (bound.x + radiiX)) / radiiX;
  float dy = std::fabs(p.y - (bound.y + radiiY)) / radiiY;
  return dx + dy < 1.0;
}
