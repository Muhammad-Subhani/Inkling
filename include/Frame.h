#include "raylib.h"
#include <cmath>
#include <raylib.h>
class SelectionFrame {
public:
  enum Edge : unsigned { LEFT = 1, RIGHT = 2, TOP = 4, BOTTOM = 8 };
  Rectangle rect;
  float range;
  SelectionFrame(Rectangle bound, float zoom, float angle) {
    float Pad = 8.0f;
    rect.x = bound.x - Pad;
    rect.y = bound.y - Pad;
    rect.width = bound.width + 2 * Pad;
    rect.height = bound.height + 2 * Pad;
    range = 4.0f / zoom;
    this->angle = angle;
  }
  Vector2 RotatePointInEdgesHit(Vector2 points, Vector2 center,
                                float angle) const {
    float angleRad = angle * DEG2RAD;
    Vector2 d = {points.x - center.x, points.y - center.y};
    float dx = d.x * std::cos(angleRad) - d.y * std::sin(angleRad);
    float dy = d.x * std::sin(angleRad) + d.y * std::cos(angleRad);
    return {dx + center.x, dy + center.y};
  }
  float angle;
  Rectangle GetRect() const { return rect; }
  unsigned int HitEdges(Vector2 p) const;
  static Rectangle ApplyResizing(Rectangle Start, unsigned edges, Vector2 p);
};
