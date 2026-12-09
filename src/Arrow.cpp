#include "../include/Arrow.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <raylib.h>
#include <vector>
Arrow::Arrow(Vector2 A, Vector2 B) : BoundedShape(A, B) {
  Start = A;
  End = B;
  Mid = {(A.x + B.x) / 2, (A.y + B.y) / 2};
}

void Arrow::DrawMiniMap(float miniZoom, Color fillColor) const {
  Rectangle temp = GetBounds();
  Vector2 center = {temp.x + temp.width * 0.5f, temp.y + temp.height * 0.5f};
  Vector2 nstart = (angle != 0.0f) ? Rotate(Start, center, angle) : Start;
  Vector2 nmid = (angle != 0.0f) ? Rotate(Mid, center, angle) : Mid;
  Vector2 nend = (angle != 0.0f) ? Rotate(End, center, angle) : End;
  Vector2 C = {2.0f * nmid.x - (nstart.x + nend.x) * 0.5f,
               2.0f * nmid.y - (nstart.y + nend.y) * 0.5f};

  float t = std::max(thickness, 3.0f / std::max(miniZoom, 1e-4f));
  constexpr int SEGS = 12;
  Vector2 prev = nstart;
  for (int i = 1; i <= SEGS; ++i) {
    float u = (float)i / (float)SEGS;
    float inv = 1.0f - u;
    Vector2 pt = {inv * inv * nstart.x + 2.0f * inv * u * C.x + u * u * nend.x,
                  inv * inv * nstart.y + 2.0f * inv * u * C.y + u * u * nend.y};
    DrawLineEx(prev, pt, t, fillColor);
    DrawCircleV(pt, t * 0.5f, fillColor);
    prev = pt;
  }
  DrawCircleV(nstart, t * 0.5f, fillColor);
}
void Arrow::Draw() const {
  Rectangle temp = GetBounds();
  Vector2 center = {temp.x + temp.width / 2, temp.y + temp.height / 2};
  Vector2 nstart = Start;
  Vector2 nmid = Mid;
  Vector2 nend = End;
  if (angle != 0) {
    nstart = Rotate(Start, center, angle);
    nmid = Rotate(Mid, center, angle);
    nend = Rotate(End, center, angle);
  }
  Vector2 C;
  C.x = 2 * nmid.x - (nstart.x + nend.x) / 2;
  C.y = 2 * nmid.y - (nstart.y + nend.y) / 2;

  float Distance =
      std::sqrt(std::pow(nend.x - C.x, 2) + std::pow(nend.y - C.y, 2));
  if (Distance < 1e-4f) {
    DrawCircleV(nstart, thickness * 0.5f, color);
    return;
  }
  Vector2 direction = {(nend.x - C.x) / Distance, (nend.y - C.y) / Distance};
  Vector2 arrowHead = {-Length * direction.x, -Length * direction.y};
  float Angle = 25 * DEG2RAD;
  Vector2 arrowHeadone;
  arrowHeadone.x =
      std::cos(Angle) * arrowHead.x - std::sin(Angle) * arrowHead.y;
  arrowHeadone.y =
      arrowHead.x * std::sin(Angle) + arrowHead.y * std::cos(Angle);
  arrowHeadone = {arrowHeadone.x + nend.x, arrowHeadone.y + nend.y};
  // second
  Vector2 arrowHeadtwo;
  arrowHeadtwo.x =
      std::cos(-Angle) * arrowHead.x - std::sin(-Angle) * arrowHead.y;
  arrowHeadtwo.y =
      arrowHead.x * std::sin(-Angle) + arrowHead.y * std::cos(-Angle);
  arrowHeadtwo = {arrowHeadtwo.x + nend.x, arrowHeadtwo.y + nend.y};
  // curve point
  Vector2 res1 = RotateVec({arrowHead.x * 0.7f, arrowHead.y * 0.7f}, 15);
  Vector2 res2 = RotateVec({arrowHead.x * 0.7f, arrowHead.y * 0.7f}, -15);
  Vector2 center1 = {nend.x + res1.x, nend.y + res1.y};
  Vector2 center2 = {nend.x + res2.x, nend.y + res2.y};
  Vector2 ogline[3] = {nstart, C, nend};
  DrawSplineBezierQuadratic(ogline, 3, thickness, color);
  Vector2 points1[3] = {nend, center1, arrowHeadone};
  DrawSplineBezierQuadratic(points1, 3, thickness, color);
  Vector2 points2[3] = {nend, center2, arrowHeadtwo};
  DrawSplineBezierQuadratic(points2, 3, thickness, color);

  float capR = thickness * 0.5f;
  DrawCircleV(nstart, capR, color);
  DrawCircleV(nend, capR, color);
  DrawCircleV(arrowHeadone, capR, color);
  DrawCircleV(arrowHeadtwo, capR, color);
}
bool Arrow::HandlesAt(Vector2 P, float range) const {
  Rectangle temp = GetBounds();
  Vector2 center = {temp.x + temp.width / 2, temp.y + temp.height / 2};
  Vector2 p = P;
  if (angle != 0) {
    p = Rotate(P, center, -angle);
  }
  if (GetDistanceCONST(Start, p) <= range) {

    return true;
  } else if (GetDistanceCONST(Mid, p) <= range) {
    return true;
  } else if (GetDistanceCONST(End, p) <= range) {
    return true;
  } else
    return false;
}
bool Arrow::IsClickOnArrowHandles(Vector2 P, float zoom) {
  Rectangle temp = GetBounds();
  Vector2 center = {temp.x + temp.width / 2, temp.y + temp.height / 2};
  Vector2 p = P;
  if (angle != 0) {
    p = Rotate(P, center, -angle);
  }
  if (GetDistance(Start, p) <= 6 / zoom) {
    pointsStatus[0] = 1;
    return true;
  } else if (GetDistance(Mid, p) <= 6 / zoom) {
    pointsStatus[1] = 1;
    return true;
  } else if (GetDistance(End, p) <= 6 / zoom) {
    pointsStatus[2] = 1;
    return true;
  } else
    return false;
}
Rectangle Arrow::GetBounds() const {

  Vector2 C = {2 * Mid.x - (Start.x + End.x) / 2,
               2 * Mid.y - (Start.y + End.y) / 2};
  float minX = std::min(Start.x, End.x), maxX = std::max(Start.x, End.x);
  float minY = std::min(Start.y, End.y), maxY = std::max(Start.y, End.y);
  auto FindExtreme = [](float StrtPoint, float cpoint, float endPoint,
                        float &min, float &max) {
    // when the curve is quite bleek that will move out of the bounds
    // and we want to enclose it so we wanna find the extreme points
    // Curve progression Formula
    // x(t) = (1-t)^2 * StrtPoint + 2(1-t)t *cpoint + t^2 * endPoint;
    // where t represents the progress or Stage of curve at current x
    // we want the stage that is bleek .. bleek stages would have the tangent
    // is
    // == 0 so first we will check for the x then for the y
    float denominator = StrtPoint - 2 * cpoint + endPoint;
    // straignt line so return
    if (std::fabs(denominator) < 1e-6f)
      return;
    float t = (StrtPoint - cpoint) / denominator;
    if (t <= 0 || t >= 1)
      return; // not needed going outside
    float u = 1 - t;
    float v = u * u * StrtPoint + 2 * u * t * cpoint + t * t * endPoint;
    min = std::min(min, v);
    max = std::max(max, v);
  };
  FindExtreme(Start.x, C.x, End.x, minX, maxX);
  FindExtreme(Start.y, C.y, End.y, minY, maxY);
  return {minX, minY, maxX - minX, maxY - minY};
}
bool Arrow::Contains(Vector2 P, float range) const {
  Rectangle temp = GetBounds();
  Vector2 center = {temp.x + temp.width / 2, temp.y + temp.height / 2};
  if (HandlesAt(P, range)) {
    std::cout << " working " << std::endl;
    return false;
  }
  Vector2 p = P;
  if (angle != 0) {
    p = Rotate(P, center, -angle);
  }

  std::vector<Vector2> SmallerLines;
  // rotate the 3 pouints if rotated
  Vector2 nstart = Start;
  Vector2 nmid = Mid;
  Vector2 nend = End;

  Vector2 C;
  C.x = 2 * nmid.x - (nstart.x + nend.x) / 2;
  C.y = 2 * nmid.y - (nstart.y + nend.y) / 2;
  // make 20 small parts of the whole curve use each point for a line and use
  // the collision check func
  for (float i = 0; i <= 1; i += 0.05) {
    Vector2 line;
    line.x = std::pow(1 - i, 2) * nstart.x + 2 * (1.f - i) * i * C.x +
             (i * i) * nend.x;
    line.y = std::pow(1 - i, 2) * nstart.y + 2 * (1.f - i) * i * C.y +
             (i * i) * nend.y;
    SmallerLines.push_back(line);
  }
  float tol = thickness / 2.0f + 4.0f;
  for (size_t i = 1; i < SmallerLines.size(); i++) {
    if (CheckCollisionPointLine(p, SmallerLines[i - 1], SmallerLines[i], tol))
      return true;
  }
  return false;
}
bool Arrow::ClickedInBody(Vector2 P) const {
  Rectangle temp = GetBounds();
  Vector2 center = {temp.x + temp.width / 2, temp.y + temp.height / 2};
  Vector2 p = P;
  if (angle != 0) {
    p = Rotate(P, {center.x, center.y}, -angle);
  }
  return (p.x >= temp.x && p.x <= temp.x + temp.width && p.y >= temp.y &&
          p.y <= temp.y + temp.height);
}
void Arrow::MoveElement(Vector2 p) {
  Rectangle temp = GetBounds();
  std::vector<Vector2 *> vec = {&Start, &Mid, &End};
  for (auto &point : vec) {
    Vector2 diff = {point->x - temp.x, point->y - temp.y};
    point->x = p.x + diff.x;
    point->y = p.y + diff.y;
  }
}
void Arrow::BeginResize() {
  originalPoints.clear();
  originalPoints.push_back(Start);
  originalPoints.push_back(Mid);
  originalPoints.push_back(End);
  OriginalBounds = GetBounds();
}
void Arrow::SetBounds(Rectangle rect) {
  std::vector<Vector2 *> vec = {&Start, &Mid, &End};
  for (size_t i = 0; i < vec.size(); i++) {
    float tx =
        OriginalBounds.width != 0
            ? (originalPoints[i].x - OriginalBounds.x) / OriginalBounds.width
            : 0.0f;
    float ty =
        OriginalBounds.height != 0
            ? (originalPoints[i].y - OriginalBounds.y) / OriginalBounds.height
            : 0.0f;
    Vector2 Npos = {rect.x + tx * rect.width, rect.y + ty * rect.height};
    vec[i]->x = Npos.x;
    vec[i]->y = Npos.y;
  }
}
void Arrow::ChangeCenterOfShape(Vector2 nCenter) {
  Rectangle bound = GetBounds();
  Vector2 PrevCenter = {bound.x + bound.width / 2, bound.y + bound.height / 2};
  Vector2 radii = {PrevCenter.x - bound.x, PrevCenter.y - bound.y};
  // changing the new x , y
  bound.x = nCenter.x - radii.x;
  bound.y = nCenter.y - radii.y;
  MoveElement({bound.x, bound.y});
}
Rectangle Arrow::GetVisualBounds() const {
  // instead of finding the the min max point we roatate the points
  // of the original Rectangle then build a new one
  Rectangle b = GetBounds();
  if (angle == 0)
    return b;
  Vector2 c = {b.x + b.width / 2, b.y + b.height / 2};
  Vector2 q[4] = {Rotate({b.x, b.y}, c, angle),
                  Rotate({b.x + b.width, b.y}, c, angle),
                  Rotate({b.x + b.width, b.y + b.height}, c, angle),
                  Rotate({b.x, b.y + b.height}, c, angle)};
  float minX = q[0].x, maxX = q[0].x, minY = q[0].y, maxY = q[0].y;
  for (int k = 1; k < 4; k++) {
    minX = std::min(minX, q[k].x);
    maxX = std::max(maxX, q[k].x);
    minY = std::min(minY, q[k].y);
    maxY = std::max(maxY, q[k].y);
  }
  return {minX, minY, maxX - minX, maxY - minY};
}
void Arrow::SetStart(Vector2 P) {
  Rectangle temp = GetBounds();
  Vector2 center = {temp.x + temp.width / 2, temp.y + temp.height / 2};
  Vector2 p = P;
  if (angle != 0) {
    p = Rotate(P, center, -angle);
  }
  Start = p;
}
void Arrow::SetMid(Vector2 P) {
  Rectangle temp = GetBounds();
  Vector2 center = {temp.x + temp.width / 2, temp.y + temp.height / 2};
  Vector2 p = P;
  if (angle != 0) {
    p = Rotate(P, center, -angle);
  }
  Mid = p;
}
void Arrow::SetEnd(Vector2 P) {
  Rectangle temp = GetBounds();
  Vector2 center = {temp.x + temp.width / 2, temp.y + temp.height / 2};
  Vector2 p = P;
  if (angle != 0) {
    p = Rotate(P, center, -angle);
  }
  End = p;
}

void Arrow::ChangeThreePoints(Vector2 P) {
  if (pointsStatus[0])
    SetStart(P);
  else if (pointsStatus[1])
    SetMid(P);
  else if (pointsStatus[2])
    SetEnd(P);
}
void Arrow::DrawHandlesofArrow() const {
  Rectangle temp = GetBounds();
  Vector2 center = {temp.x + temp.width / 2, temp.y + temp.height / 2};
  Vector2 nstart = Start;
  Vector2 nmid = Mid;
  Vector2 nend = End;
  if (angle != 0) {
    nstart = Rotate(Start, center, angle);
    nmid = Rotate(Mid, center, angle);
    nend = Rotate(End, center, angle);
  }
  DrawCircleV(nstart, 6, Border);
  DrawCircleLinesV(nstart, 6, pointsStatus[0] ? WHITE : SEL);
  DrawCircleV(nend, 6, Border);
  DrawCircleLinesV(nend, 6, pointsStatus[2] ? WHITE : SEL);
  DrawCircleV(nmid, 6, Border);
  DrawCircleLinesV(nmid, 6, pointsStatus[1] ? WHITE : SEL);
}
