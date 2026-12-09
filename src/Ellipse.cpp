#include "../include/Ellipse.h"
#include <cmath>
#include <cstdlib>
#include <raylib.h>
#include <vector>

void Ellipse::DrawMiniMap(float /*miniZoom*/, Color fillColor) const {
  if (bound.width <= 0.0f || bound.height <= 0.0f)
    return;
  float rx = bound.width * 0.5f;
  float ry = bound.height * 0.5f;
  Vector2 c = {bound.x + rx, bound.y + ry};
  constexpr int SEGS = 32;
  Vector2 pts[SEGS + 2];
  pts[0] = c;
  for (int i = 0; i <= SEGS; ++i) {
    float rad = -2.0f * PI * (float)i / (float)SEGS;
    pts[i + 1] =
        Rotate({c.x + rx * std::cos(rad), c.y + ry * std::sin(rad)}, c, angle);
  }
  DrawTriangleFan(pts, SEGS + 2, fillColor);
}
void Ellipse::Draw() const {
  // DrawEllipseLines((int)(bound.x + bound.width / 2),
  //                  (int)(bound.y + bound.height / 2), bound.width / 2,
  //                  bound.height / 2, color);
  float radiiX = bound.width / 2.0;
  float radiiY = bound.height / 2.0;
  float centerX = bound.x + radiiX;
  float centerY = bound.y + radiiY;
  float step = 360.0 / 64.0;
  std::vector<Vector2> points;
  for (int i = 0; i < 64; i++) {
    Vector2 point =
        Rotate({(float)centerX + radiiX * std::cos(i * step * DEG2RAD),
                (float)centerY + radiiY * std::sin(i * step * DEG2RAD)},
               {centerX, centerY}, angle);
    points.push_back(point);
  }
  for (int i = 1; i < points.size(); i++) {
    DrawLineEx(points[i - 1], points[i], thickness, color);
  }
  DrawLineEx(points[0], points[points.size() - 1], thickness, color);
}
bool Ellipse::Contains(Vector2 P, float range) const {
  Vector2 p = P;
  // how to detect if the point is in the ellipse or not
  // (x-h)^2 /radiiX^2 + (y-k)^2 / radiiY^2 <= 1
  // just put the points in the x and y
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
  float EllipseFormula = std::pow((p.x - centerX) / radiiX, 2) +
                         std::pow((p.y - centerY) / radiiY, 2);
  float D = (DistanceOfClickFromCenter / std::sqrt(EllipseFormula));
  return std::abs(D - DistanceOfClickFromCenter) <= range;
  // float dx = (p.x - (bound.x + radiiX)) / radiiX;
  // float dy = (p.y - (bound.y + radiiY)) / radiiY;
  // return dx * dx + dy * dy <= 1.0;
}
bool Ellipse::ClickedInBody(Vector2 P) const {
  Vector2 p = P;
  float radiiX = bound.width / 2;
  float radiiY = bound.height / 2;
  float centerX = bound.x + radiiX;
  float centerY = bound.y + radiiY;
  if (angle != 0) {
    p = Rotate(P, {centerX, centerY}, -angle);
  }
  float dx = (p.x - (bound.x + radiiX)) / radiiX;
  float dy = (p.y - (bound.y + radiiY)) / radiiY;
  return dx * dx + dy * dy < 1.0;
}
