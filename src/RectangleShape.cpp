#include "../include/RectangleShape.h"
#include "rlgl.h"
#include <algorithm>
#include <cstdlib>
#include <raylib.h>

void RecatngleShape::DrawMiniMap(float /*miniZoom*/, Color fillColor) const {
  Rectangle r = GetBounds();
  if (r.width <= 0.0f || r.height <= 0.0f)
    return;
  Vector2 c = {r.x + r.width * 0.5f, r.y + r.height * 0.5f};
  // you manually have to set the roundness of the boreders for
  // minimap
  // using this formula
  // roundness = radius / (shortest side /2 )
  float minDim = std::min(r.width, r.height);
  float radius = std::min(12.0f, minDim * 0.25f);
  float roundness = (minDim > 0.0f) ? (radius / (minDim * 0.5f)) : 0.0f;
  // after the translation the screen moves the 0,0 at the rectangle center so
  // you tell the origin at negative halfs of the radii
  rlPushMatrix();
  rlTranslatef(c.x, c.y, 0.0f);
  rlRotatef(angle, 0.0f, 0.0f, 1.0f);
  DrawRectangleRounded({-r.width * 0.5f, -r.height * 0.5f, r.width, r.height},
                       roundness, 8, fillColor);
  rlPopMatrix();
}
void RecatngleShape::Draw() const {
  if (bound.width <= 0.0f && bound.height <= 0.0f)
    return;
  Vector2 center = {bound.x + bound.width * 0.5f,
                    bound.y + bound.height * 0.5f};
  float minDim = std::min(bound.width, bound.height);
  float radius = std::min(12.0f, minDim * 0.25f);
  float roundness = (minDim > 0.0f) ? (radius / (minDim * 0.5f)) : 0.0f;
  Color bodyFill = {color.r, color.g, color.b, 18};

  rlPushMatrix();
  rlTranslatef(center.x, center.y, 0.0f);
  rlRotatef(angle, 0.0f, 0.0f, 1.0f);
  Rectangle localRect = {-bound.width * 0.5f, -bound.height * 0.5f, bound.width,
                         bound.height};
  DrawRectangleRounded(localRect, roundness, 12, bodyFill);
  DrawRectangleRoundedLinesEx(localRect, roundness, 12, thickness, color);
  rlPopMatrix();
}
bool RecatngleShape::Contains(Vector2 P, float range) const {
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
