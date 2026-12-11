#include "../include/Ellipse.h"
#include <cmath>
#include <cstdlib>
#include <raylib.h>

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
  // in minimap you dont much need the accuracy so you just
  // draw the petals through builtin fucntion
  DrawTriangleFan(pts, SEGS + 2, fillColor);
}
void Ellipse::Draw() const {
  // find the center so you can make a pivot
  float radiiX = bound.width / 2.0f;
  float radiiY = bound.height / 2.0f;
  float centerX = bound.x + radiiX;
  float centerY = bound.y + radiiY;
  // here SEGS means the petals .. like leaf petals
  // like pizza is in the circle but cutted intop triangular parts leafs
  constexpr int SEGS = 64;
  // set is the angle between two rims
  float step = 360.0f / (float)SEGS;
  // you make a array 0th index is center + SEGS +1 points that will acts as the
  // rim points the last point SEG+1 will overlap on the 1th point to close the
  // shape
  Vector2 fanPts[SEGS + 2];
  // making hub center
  fanPts[0] = {centerX, centerY};
  for (int i = 0; i <= SEGS; i++) {
    // starting from the 1th index of the made array to plot other points using
    // x => center.x + radiiX * cos(deg)
    // y => center.y + radiiY * sin(deg)
    // the deg is negative to rotate petals anti clockwise so that mirror circle
    // is not made
    float deg = -(float)i * step; // CCW in Y-down screen space
    fanPts[i + 1] = Rotate({centerX + radiiX * std::cos(deg * DEG2RAD),
                            centerY + radiiY * std::sin(deg * DEG2RAD)},
                           {centerX, centerY}, angle);
  }
  Color bodyFill = {color.r, color.g, color.b, 18};
  // this is builtin fucntion draws like this (0, 1, 2 ) (0 , 3, 4 ).. truangles
  // using three points
  DrawTriangleFan(fanPts, SEGS + 2, bodyFill);

  float capR = thickness * 0.5f;
  for (int i = 1; i <= SEGS; i++) {
    // the old way to draw boundaries .. join the poinst of array with the lines
    // and at the juntion to make a circle of half of thickness  so that border
    // looks smooth
    DrawLineEx(fanPts[i], fanPts[i + 1], thickness, color);
    DrawCircleV(fanPts[i], capR, color);
  }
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
