#include "../include/Frame.h"
#include <cmath>
#include <raylib.h>
unsigned int SelectionFrame::HitEdges(Vector2 P) const {
  Vector2 p = P;
  float centerX = rect.x + rect.width / 2;
  float centerY = rect.y + rect.height / 2;
  if (angle != 0) {
    p = RotatePointInEdgesHit(P, {centerX, centerY}, -angle);
  }
  // decides if the click is in the X range of the element
  bool InsideX = p.x >= rect.x - range && p.x <= rect.x + rect.width + range;
  // checks if the click is in the y range of the element
  bool InsideY = p.y >= rect.y - range && p.y <= rect.y + rect.height + range;
  // im using this as a recoder .. here no set bit means you didnt successfully
  // clicked on Sides nor Vertices
  // One click means that you clicked on one SIDE
  // when there two set bits it means that yoy clicked a vertice
  int SelectionRecord = 0;
  if (InsideX && std::fabs(p.y - rect.y) <= range)
    SelectionRecord |= TOP;
  if (InsideX && std::fabs(p.y - (rect.y + rect.height)) <= range)
    SelectionRecord |= BOTTOM;
  if (InsideY && std::fabs(p.x - rect.x) <= range)
    SelectionRecord |= LEFT;
  if (InsideY && std::fabs(p.x - (rect.x + rect.width)) <= range)
    SelectionRecord |= RIGHT;
  // suppose the ends are very close so that bit record has bit setted for both
  // the Sides then what you do is you pick a side with the minimum distance
  // from the mouse the &=~ is simply removing that side from teh record by
  // flipping the bits
  if ((SelectionRecord & LEFT) && (SelectionRecord & RIGHT)) {
    if (fabsf(p.x - rect.x) < fabsf(p.x - (rect.x + rect.width)))
      SelectionRecord &= ~RIGHT;
    else
      SelectionRecord &= ~LEFT;
  }
  if ((SelectionRecord & TOP) && (SelectionRecord & BOTTOM)) {
    if (fabsf(p.y - rect.y) < fabsf(p.y - (rect.y + rect.height)))
      SelectionRecord &= ~BOTTOM;
    else
      SelectionRecord &= ~TOP;
  }
  return SelectionRecord;
}
Rectangle SelectionFrame::ApplyResizing(Rectangle Start, unsigned int edges,
                                        Vector2 p) {
  // the rectangle you selected either single element or bigger containg many
  // 4 corrds
  float Left = Start.x, Right = Start.x + Start.width;
  float Top = Start.y, Bottom = Start.y + Start.height;
  // based on the edge which is being computed (where clicked )
  // using that you do AND resulting in 1 if specified direction is selected
  if (LEFT & edges)
    Left = p.x;
  if (RIGHT & edges)
    Right = p.x;
  if (TOP & edges)
    Top = p.y;
  if (BOTTOM & edges)
    Bottom = p.y;

  // the same resulting changed rectagle
  return {Left, Top, Right - Left, Bottom - Top};
}
