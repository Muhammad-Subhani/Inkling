#include "BoundedShape.h"
#include "Theme.h"
#include <raylib.h>
class SelectionMarquee : public BoundedShape {
  const Color MARQUEE_BORDER = Theme::MARQUEE_BORDER;
  const Color MARQUEE_FILL = Theme::MARQUEE_FILL;
public:
  using BoundedShape::BoundedShape;
  void Draw() const override;
  bool Contains(Vector2 p, float range) const override;
};
