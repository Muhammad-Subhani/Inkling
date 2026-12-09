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
  float minDim = std::min(r.width, r.height);
  float radius = std::min(12.0f, minDim * 0.25f);
  float roundness = (minDim > 0.0f) ? (radius / (minDim * 0.5f)) : 0.0f;
  rlPushMatrix();
  rlTranslatef(c.x, c.y, 0.0f);
  rlRotatef(angle, 0.0f, 0.0f, 1.0f);
  DrawRectangleRounded({-r.width * 0.5f, -r.height * 0.5f, r.width, r.height},
                       roundness, 8, fillColor);
  rlPopMatrix();
}
void RecatngleShape::Draw() const {
  //  DrawRectangleLinesEx(bound, thickness, color);
  // for accomodating angle manually drawing the rect
  Vector2 center = {bound.x + (bound.width) / 2, bound.y + (bound.height) / 2};
  Vector2 TopLeft = Rotate({bound.x, bound.y}, center, angle),
          TopRight = Rotate({bound.x + bound.width, bound.y}, center, angle);
  Vector2 DownLeft = Rotate({bound.x, bound.y + bound.height}, center, angle),
          DownRight = Rotate({bound.x + bound.width, bound.y + bound.height},
                             center, angle);
  // drawing the rectangle by joing the four points
  // topleft ----topright

  DrawLineEx(TopLeft, TopRight, thickness, color);
  // downleft -- foen right
  DrawLineEx(DownLeft, DownRight, thickness, color);
  // topleft
  //  |
  //  downleft
  DrawLineEx(TopLeft, DownLeft, thickness, color);
  // top right
  //  |
  // down right
  DrawLineEx(TopRight, DownRight, thickness, color);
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
