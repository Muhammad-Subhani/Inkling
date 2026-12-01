#pragma once
#include "../include/TextShape.h"
#include "BoundedShape.h"
#include "Frame.h"
#include "RectangleShape.h"
#include "Shape.h"
#include "ShapeFactory.h"
#include <algorithm>
#include <cmath>
#include <memory>
#include <raylib.h>
#include <vector>

class Canvas {
public:
  std::unique_ptr<TextShape> TakeText(Vector2 p);
  void Add(std::unique_ptr<Shape> s);
  void Draw() const;
  Shape *PickAt(Vector2 p, float range) const;
  bool IsSelected(Shape *s) const;
  void DrawBoundaries(float zoom) const;
  void SetSelected(Vector2 p, bool SHiftLogic, float range);
  void ClearSelected();
  Shape *BodyClickedCheck(Vector2 p) const;
  void CheckForEnclosingShapes(Rectangle temp);
  Rectangle GetWholeARect() const;
  int GetSizeOfselected() const { return selected.size(); }
  void MoveAllSelectedTogether(Vector2 p);
  std::vector<Vector2> LocationOfEachElementInbounds();
  Rectangle GetWorldBound() const;
  Rectangle GetUnionRectangleCAn(Rectangle a, Rectangle b) const;
  void DrawMiniMap() const;
  Rectangle GetSelectionBounds() const;
  bool BeginResize(Vector2 worldMouse, float zoom);
  void UpdateResize(Vector2 worldMouse);
  void EndResize();

private:
  std::vector<std::unique_ptr<Shape>> shapes;
  std::vector<Rectangle> CopyOfShapes;
  std::vector<Shape *> selected;
  enum class Mode { None, Resize } mode = Mode::None;
  unsigned edges = 0;
  void DrawRectangleWiththeBounds(Rectangle Bounds, float zoom) const;
  Rectangle startBounds{};
  // this one is used to fix the bug : WHEN JUST CLICKED ON THE EDGE IT RESIZES
  // EVEN THOUGH NOT DEAGGED
  Vector2 Grab;
};
