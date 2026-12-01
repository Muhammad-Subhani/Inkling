#include "raylib.h"
#include <raylib.h>
class SelectionFrame {
public:
  enum Edge : unsigned { LEFT = 1, RIGHT = 2, TOP = 4, BOTTOM = 8 };
  Rectangle rect;
  float range;
  SelectionFrame(Rectangle bound, float zoom) {
    float Pad = 8.0f;
    rect.x = bound.x - Pad;
    rect.y = bound.y - Pad;
    rect.width = bound.width + 2 * Pad;
    rect.height = bound.height + 2 * Pad;
    range = 4.0f / zoom;
  }
  Rectangle GetRect() const { return rect; }
  unsigned int HitEdges(Vector2 p) const;
  static Rectangle ApplyResizing(Rectangle Start, unsigned edges, Vector2 p);
};
