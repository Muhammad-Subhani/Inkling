#pragma once
#include "BoundedShape.h"
#include "raylib.h"
#include <memory>
#include <raylib.h>
#include <vector>
class Arrow : public BoundedShape {
public:
  std::unique_ptr<Shape> Clone() const override {
    return std::make_unique<Arrow>(*this);
  }
  Arrow(Vector2 A, Vector2 B);
  void Draw() const override;
  void DrawMiniMap(float miniZoom, Color fillColor) const override;
  bool Contains(Vector2 p, float range) const override;
  bool ClickedInBody(Vector2 p) const override;
  void MoveElement(Vector2 p) override;
  void SetBounds(Rectangle rect) override;
  void BeginResize() override;
  Rectangle GetVisualBounds() const override;
  void ChangeCenterOfShape(Vector2 nCenter) override;
  std::vector<bool> pointsStatus{false, false, false};
  bool IsClickOnArrowHandles(Vector2 p, float zoom);
  Rectangle GetBounds() const override;
  void SetStart(Vector2 P);
  void SetMid(Vector2 P);
  void SetEnd(Vector2 P);
  void CalculateArrowHead();
  void ChangeThreePoints(Vector2 P);
  void DrawHandlesofArrow() const;
  bool HandlesAt(Vector2 P, float range) const;

private:
  Vector2 Start;
  Vector2 End;
  Vector2 Mid;
  float Length = 22.0;

  Color SEL = {154, 148, 242, 255};
  Color Border = {18, 18, 20, 255};
  static Vector2 RotateVec(Vector2 v, float angleDeg) {
    float r = angleDeg * DEG2RAD;
    return {v.x * std::cos(r) - v.y * std::sin(r),
            v.x * std::sin(r) + v.y * std::cos(r)};
  }
  float GetDistance(Vector2 A, Vector2 B) {
    return std::sqrt(std::pow(B.x - A.x, 2) + std::pow(B.y - A.y, 2));
  }
  float GetDistanceCONST(Vector2 A, Vector2 B) const {
    return std::sqrt(std::pow(B.x - A.x, 2) + std::pow(B.y - A.y, 2));
  }
  std::vector<Vector2> originalPoints;
  Rectangle OriginalBounds;
};
// #pragma once
// #include "BoundedShape.h"
// #include "raylib.h"
// #include <raylib.h>
// #include <vector>
// class Arrow : public BoundedShape {
// public:
//   Arrow(Vector2 A, Vector2 B);
//   void Draw() const override;
//   void DrawMiniMap(float miniZoom, Color fillColor) const override;
//   bool Contains(Vector2 p, float range) const override;
//   bool ClickedInBody(Vector2 p) const override;
//   void MoveElement(Vector2 p) override;
//   void SetBounds(Rectangle rect) override;
//   void BeginResize() override;
//   Rectangle GetVisualBounds() const override;
//   void ChangeCenterOfShape(Vector2 nCenter) override;
//   std::vector<bool> pointsStatus{false, false, false};
//   bool IsClickOnArrowHandles(Vector2 p, float zoom);
//   Rectangle GetBounds() const override;
//   void SetStart(Vector2 P);
//   void SetMid(Vector2 P);
//   void SetEnd(Vector2 P);
//   void CalculateArrowHead();
//   void ChangeThreePoints(Vector2 P);
//   void DrawHandlesofArrow() const;
//   bool HandlesAt(Vector2 P, float range) const;

// private:
//   Vector2 Start;
//   Vector2 End;
//   Vector2 Mid;
//   float Length = 22.0;

//   Color SEL = {154, 148, 242, 255};
//   Color Border = {18, 18, 20, 255};
//   static Vector2 RotateVec(Vector2 v, float angleDeg) {
//     float r = angleDeg * DEG2RAD;
//     return {v.x * std::cos(r) - v.y * std::sin(r),
//             v.x * std::sin(r) + v.y * std::cos(r)};
//   }
//   float GetDistance(Vector2 A, Vector2 B) {
//     return std::sqrt(std::pow(B.x - A.x, 2) + std::pow(B.y - A.y, 2));
//   }
//   float GetDistanceCONST(Vector2 A, Vector2 B) const {
//     return std::sqrt(std::pow(B.x - A.x, 2) + std::pow(B.y - A.y, 2));
//   }
//   std::vector<Vector2> originalPoints;
//   Rectangle OriginalBounds;
// };
