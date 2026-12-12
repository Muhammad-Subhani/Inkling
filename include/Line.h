#pragma once
#include "Shape.h"
#include <memory>
#include <raylib.h>

class Line : public Shape {
public:
  std::unique_ptr<Shape> Clone() const override {
    return std::make_unique<Line>(*this);
  }
  Line(Vector2 a, Vector2 b) : a_(a), b_(b) {}
  void Draw() const override;
  void DrawMiniMap(float miniZoom, Color fillColor) const override;
  bool Contains(Vector2 p, float range) const override;
  bool ClickedInBody(Vector2 p) const override;
  Rectangle GetBounds() const override;
  Rectangle GetVisualBounds() const override;
  void MoveElement(Vector2 topLeft) override;
  void ChangeCenterOfShape(Vector2 nCenter) override;
  void BeginResize() override;
  void SetBounds(Rectangle r) override;

private:
  Vector2 Center() const;
  Vector2 a_, b_;
  // snapshot taken by BeginResize, same idea as Stroke
  Vector2 origA_{}, origB_{};
  Rectangle origBounds_{};
};
// #pragma once
// #include "Shape.h"
// #include <raylib.h>

// class Line : public Shape {
// public:
//   Line(Vector2 a, Vector2 b) : a_(a), b_(b) {}
//   void Draw() const override;
//   void DrawMiniMap(float miniZoom, Color fillColor) const override;
//   bool Contains(Vector2 p, float range) const override;
//   bool ClickedInBody(Vector2 p) const override;
//   Rectangle GetBounds() const override;
//   Rectangle GetVisualBounds() const override;
//   void MoveElement(Vector2 topLeft) override;
//   void ChangeCenterOfShape(Vector2 nCenter) override;
//   void BeginResize() override;
//   void SetBounds(Rectangle r) override;

// private:
//   Vector2 Center() const;
//   Vector2 a_, b_;
//   // snapshot taken by BeginResize, same idea as Stroke
//   Vector2 origA_{}, origB_{};
//   Rectangle origBounds_{};
// };