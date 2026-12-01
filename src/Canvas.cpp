#include "../include/Canvas.h"
#include <algorithm>
#include <cstddef>
#include <raylib.h>
#include <utility>
#include <vector>

std::unique_ptr<TextShape> Canvas::TakeText(Vector2 p) {
  for (size_t i = shapes.size(); i-- > 0;) { // topmost first
    TextShape *t = dynamic_cast<TextShape *>(shapes[i].get());
    if (t && t->Contains(p, 0.0f)) {
      selected.erase(std::remove(selected.begin(), selected.end(),
                                 static_cast<Shape *>(t)),
                     selected.end());
      std::unique_ptr<TextShape> out(t);
      shapes[i].release(); // give up ownership
      shapes.erase(shapes.begin() + i);
      return out;
    }
  }
  return nullptr;
}
void Canvas::Add(std::unique_ptr<Shape> s) { shapes.push_back(std::move(s)); }
void Canvas::Draw() const {
  for (const auto &s : shapes)
    s->Draw();
}
Shape *Canvas::PickAt(Vector2 p, float range) const {
  for (auto &x : shapes) {
    if (x->Contains(p, range))
      return x.get();
  }
  return nullptr;
}
Shape *Canvas::BodyClickedCheck(Vector2 p) const {
  for (auto &x : shapes) {
    if (x->ClickedInBody(p) && IsSelected(x.get()))
      return x.get();
  }
  return nullptr;
}
bool Canvas::IsSelected(Shape *s) const {
  // the end is not the last element its the one past the last element
  // so end () is returned when the find didnt get your shape
  // and this check is what returns either true or false
  return std::find(selected.begin(), selected.end(), s) != selected.end();
}

// check mouse is in the body of whole selected chunk
bool CheckMouseINBigSelection(Vector2 p, Rectangle temp) {
  return (p.x > temp.x && p.x < temp.x + temp.width && p.y > temp.y &&
          p.y < temp.y + temp.height);
}

void Canvas::ClearSelected() { selected.clear(); }

void Canvas::SetSelected(Vector2 p, bool ShiftLogic, float range) {

  // clicked the border to resize check
  if (selected.size() >= 1) {
    SelectionFrame frame(GetSelectionBounds(), 6.0f / range);
    if (auto val = frame.HitEdges(p)) {
      return;
    }
  }
  // cheking for multiple selections
  if (selected.size() > 1) {
    if (!CheckMouseINBigSelection(p, GetWholeARect()))
      ClearSelected();
    else
      return;
  }
  // ordinary check you clicked on the border of an element
  Shape *hitted;
  // what if you are clicking on the selecting body this hanles that
  if (selected.size() == 1) {
    if (selected[0]->ClickedInBody(p))
      hitted = selected[0];
    else
      ClearSelected();
    return;
  }

  hitted = PickAt(p, range);
  if (!hitted) {
    if (!ShiftLogic)
      this->ClearSelected();
    return;
  } else if (ShiftLogic) {
    if (IsSelected(hitted))
      selected.erase(std::remove(selected.begin(), selected.end(), hitted),
                     selected.end());

    else
      selected.push_back(hitted);
  } else {
    ClearSelected();
    selected.push_back(hitted);
  }
}

// this will give a rectangle enclosing all selected shapes
Rectangle Canvas::GetWholeARect() const {
  float minX = selected[0]->GetBounds().x;
  float maxX = selected[0]->GetBounds().x + selected[0]->GetBounds().width;
  float minY = selected[0]->GetBounds().y;
  float maxY = selected[0]->GetBounds().y + selected[0]->GetBounds().height;
  for (auto &x : selected) {
    if (x->GetBounds().x + x->GetBounds().width > maxX)
      maxX = x->GetBounds().x + x->GetBounds().width;
    if (x->GetBounds().x < minX)
      minX = x->GetBounds().x;
    if (x->GetBounds().y + x->GetBounds().height > maxY)
      maxY = x->GetBounds().y + x->GetBounds().height;
    if (x->GetBounds().y < minY)
      minY = x->GetBounds().y;
  }
  return {minX, minY, maxX - minX, maxY - minY};
}

// the rectangle with the 4 bounds
void Canvas::DrawRectangleWiththeBounds(Rectangle Bounds, float zoom) const {
  const Color SEL = {150, 145, 255, 255};
  Color windowColor = {18, 18, 18, 255};
  Rectangle r = Bounds;
  DrawRectangleLinesEx(r, 1.5f / zoom, SEL);

  const float size = 6.0f / zoom; // 8 screen pixels, in world units
  Vector2 corners[4] = {{r.x, r.y},
                        {r.x + r.width, r.y},
                        {r.x, r.y + r.height},
                        {r.x + r.width, r.y + r.height}};
  for (Vector2 c : corners) {
    Rectangle h = {c.x - size / 2, c.y - size / 2, size, size};
    DrawRectangleRounded(h, 0.3f, 4,
                         windowColor); // fill hides the frame line under it
    DrawRectangleRoundedLines(h, 0.3, 4, SEL);
  }
}

// draws plane boundary or call the shape with the 4 separate edges
void Canvas::DrawBoundaries(float zoom) const {
  if (selected.size() == 0)
    return;
  const Color SEL = {150, 145, 255, 255}; // Excalidraw-ish violet
  const float PAD = 6.0f / zoom;
  float thickness = 1.5f / zoom;
  SelectionFrame frame(GetSelectionBounds(), zoom);
  DrawRectangleWiththeBounds(frame.GetRect(), zoom);
  if (selected.size() > 1) {
    for (const Shape *s : selected) {
      Rectangle b = s->GetBounds();
      Rectangle box = {b.x - PAD, b.y - PAD, b.width + 2 * PAD,
                       b.height + 2 * PAD};
      DrawRectangleLinesEx(box, thickness, SEL);
    }
  }
}

// this part runs that will tell wether SelectionMarquee is enclsoing the shape
// completely or not
void Canvas::CheckForEnclosingShapes(Rectangle temp) {
  selected.clear();
  for (auto &x : shapes) {
    Rectangle shapeBounds = x->GetBounds();
    if (temp.x <= shapeBounds.x &&
        temp.x + temp.width >= shapeBounds.width + shapeBounds.x &&
        temp.y <= shapeBounds.y &&
        temp.height + temp.y >= shapeBounds.height + shapeBounds.y)
      selected.push_back(x.get());
  }
}

void Canvas::MoveAllSelectedTogether(Vector2 p) {
  std::vector<Vector2> locs = LocationOfEachElementInbounds();
  int x = 0;
  for (auto &s : selected) {
    Vector2 newPos = {p.x + locs[x].x, p.y + locs[x].y};
    s->MoveElement(newPos);
    x++;
  }
}

// used in moving when more than one shapes
std::vector<Vector2> Canvas::LocationOfEachElementInbounds() {
  std::vector<Vector2> ans;
  Rectangle temp = GetWholeARect();
  for (auto &s : selected) {
    ans.push_back(
        Vector2{s->GetBounds().x - temp.x, s->GetBounds().y - temp.y});
  }
  return ans;
}

// a merged rectagle merging two given rectangles
Rectangle Canvas::GetUnionRectangleCAn(Rectangle a, Rectangle b) const {

  return {std::min(a.x, b.x), std::min(a.y, b.y),
          std::max(a.x + a.width, b.x + b.width) - std::min(a.x, b.x),
          std::max(a.y + a.height, b.y + b.height) - std::min(a.y, b.y)};
}

// complete world
Rectangle Canvas::GetWorldBound() const {
  Rectangle temp;
  if (shapes.size() == 0)
    return {0, 0, 0, 0};
  temp = shapes[0]->GetBounds();
  for (auto &s : shapes) {
    temp = GetUnionRectangleCAn(temp, s->GetBounds());
  }
  return temp;
}

void Canvas::DrawMiniMap() const {
  for (auto &s : shapes) {
    DrawRectangleRec(s->GetBounds(), WHITE);
  }
}

Rectangle Canvas::GetSelectionBounds() const {
  if (selected.size() == 1)
    return selected[0]->GetBounds();
  else if (selected.size() > 1)
    return GetWholeARect();
  else
    return {0, 0, 0, 0};
}
// this will run after the check when you have clicked on the boundaries
// what this function does stores the original shapes both incase of the stroke
// using the BeginResize that works only for the Stroke and {} otherwise and
// here made the vector that has the Rectangle OG shape of every selected shape
// calculate the clicking diff the one i mentioned latter
// and change the mod
bool Canvas::BeginResize(Vector2 worldMouse, float zoom) {

  if (selected.size() > 0) {
    SelectionFrame newFrame(GetSelectionBounds(), zoom);
    int val = newFrame.HitEdges(worldMouse);
    if (val != 0) {
      CopyOfShapes.clear();
      for (auto &s : selected) {
        CopyOfShapes.push_back(s->GetBounds());
        s->BeginResize();
      }
      edges = val;
      Rectangle Element = GetSelectionBounds();
      startBounds = Element;
      float ex = (edges & SelectionFrame::LEFT) ? Element.x
                                                : Element.x + Element.width;
      float ey = (edges & SelectionFrame::TOP) ? Element.y
                                               : Element.y + Element.height;
      Grab = {worldMouse.x - ex, worldMouse.y - ey};
      mode = Mode::Resize;
      return true;
    } else
      return false;
  } else
    return false;
}

void Canvas::UpdateResize(Vector2 worldMouse) {
  if (mode != Mode::Resize)
    return;
  // you need to find the exact point to start increasing the height
  // what this compensation do is that when you click the blue border .. this
  // effect will do like the click is on the edge of the shape so you feel no
  // change in the shape when clicked otherwise you ll witness a sudden change
  // in the dimensions of element
  Vector2 p = {worldMouse.x - Grab.x, worldMouse.y - Grab.y};
  // the new rectangle with the updated shape
  Rectangle Nrect = SelectionFrame::ApplyResizing(startBounds, edges, p);
  // at the very start of resizing when you click you must must have the
  // OG xs ys and height and width because you need the ratio that will make the
  // shape draw right in right proporrion this single piece will work even if
  // one is selected or more than one
  float OriginalWidth = startBounds.width != 0 ? startBounds.width : 1;
  float OriginalHeight = startBounds.height != 0 ? startBounds.height : 1;

  for (size_t i = 0; i < selected.size(); i++) {
    // one element original at the start one
    Rectangle element = CopyOfShapes[i];
    // the left point x | <-- |
    float newPointX = (element.x - startBounds.x) / OriginalWidth;
    // the right point | ->|
    float newPointX2 =
        (element.x + element.width - startBounds.x) / OriginalWidth;
    // top
    float newPointY = (element.y - startBounds.y) / OriginalHeight;
    // bottom
    float newPointY2 =
        (element.y + element.height - startBounds.y) / OriginalHeight;
    // calculated where the point will lie in the new rectangle shape
    // remember you found the ratio in the start
    // suppose that x lies at 50% of width in the OG rectangle and 30% of height
    // in order to  fit that in the new rectangle that same point must be drawn
    // at the exact ratio in the new rectangle
    // x origin of rectangle in new space is
    // newShape.x + ratio * width of newShape
    float x0 = Nrect.x + newPointX * Nrect.width,
          x1 = Nrect.x + newPointX2 * Nrect.width;
    float y0 = Nrect.y + newPointY * Nrect.height,
          y1 = Nrect.y + newPointY2 * Nrect.height;

    // here the biggest catch is that you must allow the -ve width and height
    // they will flip the rectangle horizontally or vertically raylib does this
    // so no need to think of the flipping logic
    selected[i]->SetBounds({x0, y0, x1 - x0, y1 - y0}); // signed box
  }
}
// when you done resizing change the mod
void Canvas::EndResize() { mode = Mode::None; }
