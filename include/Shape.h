#pragma once
#include <cmath>
#include <raylib.h>
#include <type_traits>
#include <vector>

class Shape {
public:
  virtual ~Shape() = default;
  // its necessary to write the = 0
  // telling the compiler to place no body in the slot of the SHape Draw
  // so suppose you created new object and inherited Shape but forgot to write
  // the Draw with out = 0 in the Shape you cant figure ouit why nothing is
  // happening = 0 gives the error telling you that no Draw is implemented
  virtual void Draw() const = 0;
  virtual void DrawMiniMap(float miniZoom, Color fillColor) const = 0;
  int GetId() const { return _id; };
  virtual bool Contains(Vector2 p, float range) const = 0;
  virtual Rectangle GetBounds() const = 0;
  virtual bool ClickedInBody(Vector2 p) const = 0;
  virtual void MoveElement(Vector2 p) = 0;
  virtual void SetBounds(Rectangle rect) = 0;
  virtual void BeginResize() = 0;
  float angle = 0;
  Vector2 Rotate(Vector2 points, Vector2 center, float angle) const {
    float angleRad = angle * DEG2RAD;
    Vector2 d = {points.x - center.x, points.y - center.y};
    float dx = d.x * std::cos(angleRad) - d.y * std::sin(angleRad);
    float dy = d.x * std::sin(angleRad) + d.y * std::cos(angleRad);
    return {dx + center.x, dy + center.y};
  }
  float GetDistance(Vector2 a, Vector2 b);
  void SetThickness(float val) { thickness = val; }
  float GetThickness() const { return thickness; }
  // does this shape have an outline whose width can change? (text does not)
  virtual bool HasStroke() const { return true; }
  void SetColor(Color c) { color = c; }
  Color GetColor() const { return color; }
  // this one is for the roatated rectangle
  virtual Rectangle GetVisualBounds() const = 0;
  virtual void ChangeCenterOfShape(Vector2 nCenter) = 0;
  virtual bool CanFill() const { return false; }
  void SetFill(Color c) { fill = c; }
  Color GetFill() const { return fill; }

protected:
  Shape();
  Color color = WHITE;
  Color fill = {0, 0, 0, 0}; // alpha 0 = no fill
  float thickness = 2;

  // fills a convex polygon (rect, diamond, ellipse) with the fill colour
  void FillPolygon(const std::vector<Vector2> &pts) const {
    if (fill.a == 0 || pts.size() < 3)
      return;
    Vector2 c{0, 0};
    for (const Vector2 &p : pts) {
      c.x += p.x;
      c.y += p.y;
    }
    c.x /= pts.size();
    c.y /= pts.size();
    for (size_t i = 0; i < pts.size(); i++) {
      Vector2 a = pts[i], b = pts[(i + 1) % pts.size()];
      // raylib culls clockwise triangles, so fix the winding per triangle
      float cross = (a.x - c.x) * (b.y - c.y) - (a.y - c.y) * (b.x - c.x);
      if (cross > 0)
        DrawTriangle(c, b, a, fill);
      else
        DrawTriangle(c, a, b, fill);
    }
  }

private:
  int _id;
  static int nextId;
};
