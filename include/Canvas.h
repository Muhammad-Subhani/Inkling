#pragma once
#include "Arrow.h"
#include "BoundedShape.h"
#include "Ellipse.h"
#include "Frame.h"
#include "RectangleShape.h"
#include "Shape.h"
#include "ShapeFactory.h"
#include "TextShape.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <raylib.h>
#include <vector>

class Canvas {
public:
  bool EraseAt(Vector2 p,
               float range); // Eraser tool (range = hit tolerance, world units)
  bool DeleteSelected();     // delete every selected shape (bottom panel trash)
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
  bool Empty() const { return shapes.empty(); }
  void DrawMiniMap(float miniZoom) const;
  uint64_t GetMiniMapDigest() const;
  Rectangle GetSelectionBounds() const;
  bool BeginResize(Vector2 worldMouse, float zoom);
  void UpdateResize(Vector2 worldMouse);
  void EndResize();
  bool BeginRotation(Vector2 worldMouse, float zoom);
  void UpdateAngle(Vector2 worldMouse);
  void EndRotation();
  Vector2 RotatePoint(Vector2 points, Vector2 center, float angle) const {
    float angleRad = angle * DEG2RAD;
    Vector2 d = {points.x - center.x, points.y - center.y};
    float dx = d.x * std::cos(angleRad) - d.y * std::sin(angleRad);
    float dy = d.x * std::sin(angleRad) + d.y * std::cos(angleRad);
    return {dx + center.x, dy + center.y};
  }
  bool ClickedONhandle(Vector2 p, float zoom);
  float GetAngleForFrame() const;
  Shape *GetLatestSelected() const {
    if (selected.size() >= 1) {
      return selected[selected.size() - 1];
    } else
      return nullptr;
  }
  Arrow *SelectedArrow = nullptr;
  const std::vector<std::unique_ptr<Shape>> &GetShapes() const {
    return shapes;
  }
  void ChangeShapesVec(std::vector<std::unique_ptr<Shape>> &s) {
    selected.clear();
    shapes = std::move(s);
  }

  // text editing: the text being edited lives here, outside `shapes`,
  // until it is committed
  bool IsEditingText() const { return activeText != nullptr; }
  void TextClick(Vector2 world); // click with the text tool
  void UpdateText();             // typing + Esc to commit
  void CommitText();             // finish editing

private:
  std::vector<std::unique_ptr<Shape>> shapes;
  std::vector<Rectangle> CopyOfShapes;
  std::vector<Shape *> selected;
  std::unique_ptr<TextShape> activeText;
  enum class Mode { None, Resize, Rotate } mode = Mode::None;
  unsigned edges = 0;
  void DrawRectangleWiththeBounds(Rectangle Bounds, float zoom,
                                  float angle) const;
  Rectangle startBounds{};
  // this one is used to fix the bug : WHEN JUST CLICKED ON THE EDGE IT RESIZES
  // EVEN THOUGH NOT DEAGGED
  Vector2 Grab;
  Vector2 FixedCenter;
  Vector2 CenterOftheSelectedFrame;
  float MouseAngleAtStart;
  std::vector<Vector2> CentersOfEverySelected;
  std::vector<float> AngleOfEveryShape;
  float AngleForGroup = 0.0;
  Rectangle CopyFrame;
};
