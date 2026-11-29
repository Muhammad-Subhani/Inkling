#pragma once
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
  int GetId() const { return _id; };
  virtual bool Contains(Vector2 p, float range) const = 0;
  virtual Rectangle GetBounds() const = 0;
  virtual bool ClickedInBody(Vector2 p) const = 0;
  virtual void MoveElement(Vector2 p) = 0;
  virtual void Resize(Vector2 p) = 0;
  virtual bool CheckIsVertexClicked(Vector2 p, float range) = 0;
  virtual void SetAllCorners() = 0;
  virtual bool CheckIsSideClicked(Vector2 p, float range) = 0;

protected:
  Shape();
  Color color = WHITE;
  float thickness = 2;
  std::vector<Vector2> allCorners{4};
  Vector2 anchor = {0, 0};
  int cornerGrabbed = -1;
  int SideGrabbed = -1;
  virtual bool checkSlope(Vector2 A, Vector2 B, Vector2 P, float range) = 0;

private:
  int _id;
  static int nextId;
};
