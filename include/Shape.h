#pragma once
#include <cmath>
#include <memory>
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
  // this one is for the roatated rectangle
  virtual Rectangle GetVisualBounds() const = 0;
  virtual void ChangeCenterOfShape(Vector2 nCenter) = 0;
  // Copy keeps the id (implicit copy ctor copies _id). History matches by id.
  virtual std::unique_ptr<Shape> Clone() const { return nullptr; }

protected:
  Shape();
  Color color = WHITE;
  float thickness = 2;

private:
  int _id;
  static int nextId;
};
// #pragma once
// #include <cmath>
// #include <raylib.h>
// #include <type_traits>
// #include <vector>

// class Shape {
// public:
//   virtual ~Shape() = default;
//   // its necessary to write the = 0
//   // telling the compiler to place no body in the slot of the SHape Draw
//   // so suppose you created new object and inherited Shape but forgot to write
//   // the Draw with out = 0 in the Shape you cant figure ouit why nothing is
//   // happening = 0 gives the error telling you that no Draw is implemented
//   virtual void Draw() const = 0;
//   virtual void DrawMiniMap(float miniZoom, Color fillColor) const = 0;
//   int GetId() const { return _id; };
//   virtual bool Contains(Vector2 p, float range) const = 0;
//   virtual Rectangle GetBounds() const = 0;
//   virtual bool ClickedInBody(Vector2 p) const = 0;
//   virtual void MoveElement(Vector2 p) = 0;
//   virtual void SetBounds(Rectangle rect) = 0;
//   virtual void BeginResize() = 0;
//   float angle = 0;
//   Vector2 Rotate(Vector2 points, Vector2 center, float angle) const {
//     float angleRad = angle * DEG2RAD;
//     Vector2 d = {points.x - center.x, points.y - center.y};
//     float dx = d.x * std::cos(angleRad) - d.y * std::sin(angleRad);
//     float dy = d.x * std::sin(angleRad) + d.y * std::cos(angleRad);
//     return {dx + center.x, dy + center.y};
//   }
//   float GetDistance(Vector2 a, Vector2 b);
//   void SetThickness(float val) { thickness = val; }
//   // this one is for the roatated rectangle
//   virtual Rectangle GetVisualBounds() const = 0;
//   virtual void ChangeCenterOfShape(Vector2 nCenter) = 0;

// protected:
//   Shape();
//   Color color = WHITE;
//   float thickness = 2;

// private:
//   int _id;
//   static int nextId;
// };
