#include "../include/Canvas.h"
#include "../include/Theme.h"
#include "rlgl.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <ostream>
#include <raylib.h>
#include <typeinfo>
#include <utility>
#include <vector>

// ===================== undo / redo plumbing =====================
namespace {
bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }
bool SameState(const Shape &a, const Shape &b) {
  Rectangle x = a.GetBounds(), y = b.GetBounds();
  return Near(a.angle, b.angle) && Near(x.x, y.x) && Near(x.y, y.y) &&
         Near(x.width, y.width) && Near(x.height, y.height);
}
} // namespace

// Snapshot the selected shapes. append=true adds shapes that aren't already in
// the snapshot (used after SetSelected so a freshly clicked shape is covered).
void Canvas::BeginEdit(bool append) {
  if (!append)
    snapshot.clear();
  for (Shape *s : selected) {
    bool have = false;
    for (auto &c : snapshot)
      if (c && c->GetId() == s->GetId()) {
        have = true;
        break;
      }
    if (!have)
      snapshot.push_back(s->Clone());
  }
}

void Canvas::EndGesture() {
  for (auto &before : snapshot) {
    if (!before)
      continue;
    for (size_t i = 0; i < shapes.size(); i++) {
      if (shapes[i]->GetId() != before->GetId())
        continue;
      if (!SameState(*before, *shapes[i])) {
        Edit e;
        e.id = before->GetId();
        e.index = i;
        e.before = std::move(before);
        e.after = shapes[i]->Clone();
        pending.edits.push_back(std::move(e));
      }
      break;
    }
  }
  snapshot.clear();
  CommitGesture(); // also flushes eraser edits
}

void Canvas::CommitGesture() {
  if (pending.Empty())
    return;
  history.Push(std::move(pending));
  pending = Command{};
}

// shapes are about to be freed/replaced: drop every raw pointer into them
void Canvas::ResetInteractionState() {
  selected.clear();
  SelectedArrow = nullptr;
  mode = Mode::None;
  AngleForGroup = 0;
  snapshot.clear();
}

bool Canvas::Undo() {
  if (activeText)
    return false;
  CommitGesture();
  ResetInteractionState();
  return history.Undo(shapes);
}

bool Canvas::Redo() {
  if (activeText)
    return false;
  CommitGesture();
  ResetInteractionState();
  return history.Redo(shapes);
}

// Eraser tool: removes every shape hit at p (range = hit tolerance in world units)
bool Canvas::EraseAt(Vector2 p, float range) {
  bool any = false;
  for (size_t i = shapes.size(); i-- > 0;) { // backwards so erase() doesn't skip elements
    if (shapes[i]->Contains(p, range)) {
      Shape *raw = shapes[i].get();
      Edit e;
      e.id = raw->GetId();
      e.index = i;
      e.before = raw->Clone();
      pending.edits.push_back(std::move(e)); // committed on mouse release
      selected.erase(std::remove(selected.begin(), selected.end(), raw),
                     selected.end()); // no dangling pointer in selected
      shapes.erase(shapes.begin() + i); // unique_ptr frees the shape
      any = true;
    }
  }
  return any;
}

std::unique_ptr<TextShape> Canvas::TakeText(Vector2 p) {
  for (size_t i = shapes.size(); i-- > 0;) { // topmost first
    TextShape *t = dynamic_cast<TextShape *>(shapes[i].get());
    if (t && t->Contains(p, 0.0f)) {
      selected.erase(std::remove(selected.begin(), selected.end(),
                                 static_cast<Shape *>(t)),
                     selected.end());
      takenIndex = i;
      std::unique_ptr<TextShape> out(t);
      shapes[i].release(); // give up ownership
      shapes.erase(shapes.begin() + i);
      return out;
    }
  }
  return nullptr;
}

// ---- text editing: the text being edited lives in activeText until committed
void Canvas::TextClick(Vector2 world) {
  // clicking inside the text being edited just moves the caret
  if (activeText && activeText->Contains(world, 0.0f)) {
    activeText->SetCursorFromClick(world);
    return;
  }
  CommitText();
  while (GetCharPressed() != 0) {
  } // drop keys typed before the click
  activeText = TakeText(world); // existing text under the mouse?
  if (activeText) {
    textBefore = activeText->Clone(); // state before this edit session
    activeText->SetEditing(true);
    activeText->SetCursorFromClick(world);
  } else {
    textBefore.reset();
    activeText = std::make_unique<TextShape>(world);
  }
}

void Canvas::UpdateText() {
  if (activeText)
    activeText->HandleTyping();
  if (IsKeyPressed(KEY_ESCAPE))
    CommitText();
}

void Canvas::CommitText() {
  if (!activeText)
    return;
  activeText->SetEditing(false);
  std::string finalText = activeText->Text();

  if (!activeText->Empty()) {
    Edit e;
    e.id = activeText->GetId();
    e.index = shapes.size();
    e.after = activeText->Clone();
    shapes.push_back(std::move(activeText));
    if (!textBefore) { // brand-new text
      pending.edits.push_back(std::move(e));
    } else if (static_cast<TextShape &>(*textBefore).Text() != finalText) {
      e.index = takenIndex; // edited existing text
      e.before = std::move(textBefore);
      pending.edits.push_back(std::move(e));
    }
  } else if (textBefore) { // existing text emptied = erased
    Edit e;
    e.id = textBefore->GetId();
    e.index = takenIndex;
    e.before = std::move(textBefore);
    pending.edits.push_back(std::move(e));
  }
  activeText.reset(); // empty new text is discarded
  textBefore.reset();
  CommitGesture();
}

void Canvas::Add(std::unique_ptr<Shape> s) {
  Edit e;
  e.id = s->GetId();
  e.index = shapes.size();
  e.after = s->Clone();
  if (!e.after) {
    TraceLog(LOG_ERROR, "Clone() missing on %s", typeid(*s).name());
    assert(false);
  }
  shapes.push_back(std::move(s));
  pending.edits.push_back(std::move(e));
  CommitGesture();
}

// ===================== drawing / selection (unchanged from UIredesign) =====================
// Draw the whole canvas
void Canvas::Draw() const {
  for (const auto &s : shapes)
    s->Draw();
  if (activeText) // the text being edited, with its blinking caret
    activeText->Draw();
}

// do the boundary click check for selecting a element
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

// whole working base here if selected element is one uses its angle otherwise
// use the AngleForGroup which is computed down below as delAngle
float Canvas::GetAngleForFrame() const {
  if (selected.size() == 1)
    return selected[0]->angle;
  else if (selected.size() > 1) {
    return AngleForGroup;
  } else
    return 0.0;
}
void Canvas::ClearSelected() { selected.clear(); }

// this is small circe o on the 24 px top of the boundary of the element
// or the group of element this func checks either you have clicked on it or not
bool Canvas::ClickedONhandle(Vector2 worldMouse, float range) {
  if (selected.size() == 0)
    return false;
  float z = 6.0 / range;
  SelectionFrame frame(GetSelectionBounds(), z, GetAngleForFrame());
  Vector2 halfheight_width = {frame.rect.width / 2, frame.rect.height / 2};
  Vector2 Handle = {frame.rect.x + frame.rect.width / 2, frame.rect.y - 24 / z};
  if (GetAngleForFrame() != 0)
    worldMouse = RotatePoint(worldMouse,
                             {(float)frame.rect.x + frame.rect.width / 2,
                              (float)frame.rect.y + frame.rect.height / 2},
                             -GetAngleForFrame());
  float Distance = std::sqrt(std::pow(worldMouse.x - Handle.x, 2) +
                             std::pow(worldMouse.y - Handle.y, 2));

  if (Distance <= range) {
    return true;
  } else {
    return false;
  }
}
void Canvas::SetSelected(Vector2 p, bool ShiftLogic, float range) {
  std::cout << " Check 1 " << std::endl;
  // clicked the border to resize check
  if (selected.size() >= 1) {
    SelectionFrame frame(GetSelectionBounds(), 6.0f / range,
                         GetAngleForFrame());
    if (auto val = frame.HitEdges(p)) {
      return;
    }
  }
  if (ClickedONhandle(p, range))
    return;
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
    Arrow *res = dynamic_cast<Arrow *>(selected[0]);
    if (res && res->HandlesAt(p, range)) {
      SelectedArrow = res;
      ClearSelected();
      return;
    }
    if (selected[0]->ClickedInBody(p)) {
      hitted = selected[0];
    } else {
      ClearSelected();
    }
    return;
  }

  hitted = PickAt(p, range);
  std::cout << " Check 2 " << std::endl;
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
  float minX = selected[0]->GetVisualBounds().x;
  float maxX =
      selected[0]->GetVisualBounds().x + selected[0]->GetVisualBounds().width;
  float minY = selected[0]->GetVisualBounds().y;
  float maxY =
      selected[0]->GetVisualBounds().y + selected[0]->GetVisualBounds().height;
  for (auto &x : selected) {
    if (x->GetVisualBounds().x + x->GetVisualBounds().width > maxX)
      maxX = x->GetVisualBounds().x + x->GetVisualBounds().width;
    if (x->GetVisualBounds().x < minX)
      minX = x->GetVisualBounds().x;
    if (x->GetVisualBounds().y + x->GetVisualBounds().height > maxY)
      maxY = x->GetVisualBounds().y + x->GetVisualBounds().height;
    if (x->GetVisualBounds().y < minY)
      minY = x->GetVisualBounds().y;
  }
  return {minX, minY, maxX - minX, maxY - minY};
}

// the rectangle with the 4 bounds
void Canvas::DrawRectangleWiththeBounds(Rectangle Bounds, float zoom,
                                        float angle) const {
  Rectangle r = Bounds;
  const Color SEL = Theme::SELECTION_STROKE;
  const Color windowColor = Theme::CANVAS_BG;
  const float size = 7.5f / zoom;
  const float strokeW = 1.5f / zoom;
  const float handleStrokeW = 1.25f / zoom;
  const float hw = r.width / 2, hh = r.height / 2;
  const Vector2 c = {r.x + hw, r.y + hh};
  // this is the rgl component thing  its similar to the camera used it for
  // rotating the boundary primary one with the handle Save the current 2D world
  rlPushMatrix();
  // move the specified portion to the frame origin to 0,0
  rlTranslatef(c.x, c.y, 0);
  // now the things which are in frame rotate them
  rlRotatef(angle, 0, 0, 1);
  // afterwards the screen frame center is 0,0
  // so you draw thinsg using the hh which is half height and hw half width
  // everything below is in LOCAL coordinates, (0,0) = frame center
  DrawRectangleLinesEx({-hw, -hh, r.width, r.height}, strokeW, SEL);

  Vector2 corners[4] = {{-hw, -hh}, {hw, -hh}, {-hw, hh}, {hw, hh}};
  for (Vector2 p : corners) {
    Rectangle h = {p.x - size / 2, p.y - size / 2, size, size};
    DrawRectangleRounded(h, 0.25f, 4, windowColor);
    DrawRectangleRoundedLinesEx(h, 0.25f, 4, handleStrokeW, SEL);
  }
  const float rotRadius = 5.0f / zoom;
  const float rotOffset = 24.0f / zoom;
  Vector2 rot = {0, -hh - rotOffset}; // rotation handle, above top edge
  DrawLineEx({0, -hh}, {0, -hh - rotOffset + rotRadius}, handleStrokeW, SEL);
  DrawCircleV(rot, rotRadius, windowColor);
  DrawRing(rot, rotRadius - handleStrokeW * 0.5f,
           rotRadius + handleStrokeW * 0.5f, 0.0f, 360.0f, 24, SEL);
  // save the frame in the original world
  rlPopMatrix();
}

// draws plane boundary or call the shape with the 4 separate edges
void Canvas::DrawBoundaries(float zoom) const {
  if (selected.size() == 0)
    return;
  const Color SEL = Theme::SELECTION_STROKE;
  const float PAD = 6.0f / zoom;
  float thickness = 1.5f / zoom;
  Arrow *res = nullptr;
  if (selected.size() == 1)
    res = dynamic_cast<Arrow *>(selected[0]);
  if (res) {
    res->DrawHandlesofArrow();
  }
  SelectionFrame frame(GetSelectionBounds(), zoom, GetAngleForFrame());
  DrawRectangleWiththeBounds(frame.GetRect(), zoom, GetAngleForFrame());
  // this portion manually draws the inner boundaries when you selectd more than
  // one thing its necessary to roatte them with the angle of the shape other
  // wise in group rotation this will roatate separately
  if (selected.size() > 1) {
    for (auto &s : selected) {
      Rectangle b = s->GetBounds();
      Rectangle bound = {b.x - PAD, b.y - PAD, b.width + 2 * PAD,
                         b.height + 2 * PAD};
      Vector2 center = {bound.x + (bound.width) / 2,
                        bound.y + (bound.height) / 2};
      Vector2 TopLeft = RotatePoint({bound.x, bound.y}, center, s->angle),
              TopRight = RotatePoint({bound.x + bound.width, bound.y}, center,
                                     s->angle);
      Vector2 DownLeft = RotatePoint({bound.x, bound.y + bound.height}, center,
                                     s->angle),
              DownRight =
                  RotatePoint({bound.x + bound.width, bound.y + bound.height},
                              center, s->angle);
      DrawLineEx(TopLeft, TopRight, thickness, SEL);
      DrawLineEx(DownLeft, DownRight, thickness, SEL);
      DrawLineEx(TopLeft, DownLeft, thickness, SEL);
      DrawLineEx(TopRight, DownRight, thickness, SEL);
    }
  }
}
// NOTE THAT GetVisualBounds is the bound that is considering the roatation
// rectangle or shape is enclosed in it or not this part runs that will tell
// wether SelectionMarquee is enclsoing the shape completely or not
void Canvas::CheckForEnclosingShapes(Rectangle temp) {
  if (temp.width == 0 || temp.height == 0)
    return;
  selected.clear();
  for (auto &x : shapes) {
    Rectangle shapeBounds = x->GetVisualBounds();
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
  // dont use GetVisualBounds here otherwise the movement of the selected part
  // will go on in inccraesing the height somehow i dont knwo Y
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
  temp = shapes[0]->GetVisualBounds();
  for (auto &s : shapes) {
    temp = GetUnionRectangleCAn(temp, s->GetVisualBounds());
  }
  return temp;
}

void Canvas::DrawMiniMap(float miniZoom) const {
  for (const auto &s : shapes) {
    s->DrawMiniMap(miniZoom, Theme::MINIMAP_SHAPE_FILL);
  }
}

uint64_t Canvas::GetMiniMapDigest() const {
  uint64_t h = 14695981039346656037ULL;
  auto mix = [&](uint64_t v) {
    h ^= v;
    h *= 1099511628211ULL;
  };
  auto mixFloat = [&](float f) {
    uint32_t bits = 0;
    std::memcpy(&bits, &f, sizeof(bits));
    mix(bits);
  };
  mix((uint64_t)shapes.size());
  for (const auto &s : shapes) {
    mix((uint64_t)s->GetId());
    Rectangle vb = s->GetVisualBounds();
    mixFloat(vb.x);
    mixFloat(vb.y);
    mixFloat(vb.width);
    mixFloat(vb.height);
    mixFloat(s->angle);
  }
  return h;
}

Rectangle Canvas::GetSelectionBounds() const {
  if (selected.size() == 1)
    return selected[0]->GetBounds();
  else if (selected.size() > 1) {
    if (mode == Mode::Rotate)
      return CopyFrame;
    return GetWholeARect();
  } else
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
    SelectionFrame newFrame(GetSelectionBounds(), zoom, GetAngleForFrame());
    int val = newFrame.HitEdges(worldMouse);
    // necesaries copies are made inorder to do correct resizing and rotation
    if (val != 0) {
      CopyOfShapes.clear();
      for (auto &s : selected) {
        CopyOfShapes.push_back(s->GetBounds());
        s->BeginResize();
      }
      edges = val;
      Rectangle Element = GetSelectionBounds();
      startBounds = Element;
      // used for roatation
      FixedCenter = {Element.x + Element.width / 2,
                     Element.y + Element.height / 2};
      float ex = (edges & SelectionFrame::LEFT) ? Element.x
                                                : Element.x + Element.width;
      float ey = (edges & SelectionFrame::TOP) ? Element.y
                                               : Element.y + Element.height;
      // since the stroing of the shapes is in local points its the roatation
      // angle that make them look roatated so inordder to accoomodate correct
      // calculation you have to unroatte the mouse the same angle
      worldMouse = RotatePoint(worldMouse, FixedCenter, -GetAngleForFrame());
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
  // the Same reason to unroatate the mouse because you will always do
  // calculation in loccal not rotated version
  Vector2 p = worldMouse;
  if (GetAngleForFrame() != 0) {
    p = RotatePoint(p, FixedCenter, -GetAngleForFrame());
  }

  p = {p.x - Grab.x, p.y - Grab.y};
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

    // rotat6ion accomnodation part here
    // *WHAT THIS DO ...
    // this fix avoids teh shape to roam of bubbles when you try to rotate a
    // shape basically after resizing you get a new center in order to get
    // correct results you have to roatate it also to FixedCenter which is OG
    // shapes center OR OG groups center
    Vector2 Localcenter = {x0 + (x1 - x0) / 2, y0 + (y1 - y0) / 2};
    Vector2 width_height = {x1 - x0, y1 - y0};
    Localcenter = RotatePoint(Localcenter, FixedCenter, GetAngleForFrame());
    x0 = Localcenter.x - width_height.x / 2;
    y0 = Localcenter.y - width_height.y / 2;
    // **after this the center is roatated or translated using the center and
    // the radii built new LOCAL shape ans call resizing here the biggest catch
    // is that you must allow the -ve width and height they will flip the
    // rectangle horizontally or vertically raylib does this so no need to think
    // of the flipping logic
    selected[i]->SetBounds(
        {x0, y0, width_height.x, width_height.y}); // signed box
  }
}
// when you done resizing change the mod
void Canvas::EndResize() { mode = Mode::None; }

// Rotation Part
bool Canvas::BeginRotation(Vector2 worldMouse, float range) {
  if (selected.size() == 0)
    return false;
  if (ClickedONhandle(worldMouse, range)) {
    if (selected.size() > 1) {
      // all the necessary Group or shape info needed in order to make correct
      // roattion
      CopyFrame = GetWholeARect();
      Rectangle temp = GetSelectionBounds();
      CenterOftheSelectedFrame = {temp.x + temp.width / 2,
                                  temp.y + temp.height / 2};
      Vector2 d = {worldMouse.x - CenterOftheSelectedFrame.x,
                   worldMouse.y - CenterOftheSelectedFrame.y};
      MouseAngleAtStart = std::atan2(d.y, d.x) * RAD2DEG + 90;
      // stroing ecnter of each shape
      CentersOfEverySelected.clear();
      AngleOfEveryShape.clear();
      for (auto &s : selected) {
        Vector2 center = {s->GetBounds().x + s->GetBounds().width / 2,
                          s->GetBounds().y + s->GetBounds().height / 2};
        CentersOfEverySelected.push_back(center);
        AngleOfEveryShape.push_back(s->angle);
      }
    }
    mode = Mode::Rotate;
    return true;
  } else {
    mode = Mode::None;
    return false;
  }
}
void Canvas::UpdateAngle(Vector2 worldMouse) {
  if (selected.size() == 0)
    return;
  Vector2 mouse = worldMouse;
  if (selected.size() == 1) {
    Rectangle temp = GetSelectionBounds();
    Vector2 center = {temp.x + temp.width / 2, temp.y + temp.height / 2};
    Vector2 d = {mouse.x - center.x, mouse.y - center.y};
    selected[0]->angle = std::atan2(d.y, d.x) * RAD2DEG + 90;
  } else {
    Vector2 d = {mouse.x - CenterOftheSelectedFrame.x,
                 mouse.y - CenterOftheSelectedFrame.y};
    float Angle1 = std::atan2(d.y, d.x) * RAD2DEG + 90;
    float delAngle = Angle1 - MouseAngleAtStart;
    AngleForGroup = delAngle;
    // loop over the array rotate the center of every shape about the Center of
    // selection frame and add delta andle to their angle
    for (size_t i = 0; i < selected.size(); i++) {
      Vector2 Ncenter = CentersOfEverySelected[i];
      Ncenter = RotatePoint(Ncenter, CenterOftheSelectedFrame, delAngle);
      float Nangle = AngleOfEveryShape[i] + delAngle;
      selected[i]->angle = Nangle;
      selected[i]->ChangeCenterOfShape(Ncenter);
    }
  }
}
void Canvas::EndRotation() {
  mode = Mode::None;
  AngleForGroup = 0;
}
// #include "../include/Canvas.h"
// #include "../include/Theme.h"
// #include "rlgl.h"
// // #include "../../raylib/src/rlgl.h"
// #include <algorithm>
// #include <cmath>
// #include <cstddef>
// #include <cstring>
// #include <ostream>
// #include <raylib.h>
// #include <utility>
// #include <vector>

// // Eraser tool: removes every shape hit at p (range = hit tolerance in world units)
// bool Canvas::EraseAt(Vector2 p, float range) {
//   bool any = false;
//   for (size_t i = shapes.size(); i-- > 0;) { // backwards so erase() doesn't skip elements
//     if (shapes[i]->Contains(p, range)) {
//       Shape *raw = shapes[i].get();
//       // erase-remove idiom: std::remove shifts the elements that are not `raw`
//       // to the front and returns the new logical end; erase() then chops the tail
//       selected.erase(std::remove(selected.begin(), selected.end(), raw),
//                      selected.end());   // no dangling pointer in selected
//       shapes.erase(shapes.begin() + i); // unique_ptr frees the shape
//       any = true;
//     }
//   }
//   return any;
// }

// std::unique_ptr<TextShape> Canvas::TakeText(Vector2 p) {
//   for (size_t i = shapes.size(); i-- > 0;) { // topmost first
//     TextShape *t = dynamic_cast<TextShape *>(shapes[i].get());
//     if (t && t->Contains(p, 0.0f)) {
//       selected.erase(std::remove(selected.begin(), selected.end(),
//                                  static_cast<Shape *>(t)),
//                      selected.end());
//       std::unique_ptr<TextShape> out(t);
//       shapes[i].release(); // give up ownership
//       shapes.erase(shapes.begin() + i);
//       return out;
//     }
//   }
//   return nullptr;
// }

// // ---- text editing: the text being edited lives in activeText until committed
// void Canvas::TextClick(Vector2 world) {
//   // clicking inside the text being edited just moves the caret
//   if (activeText && activeText->Contains(world, 0.0f)) {
//     activeText->SetCursorFromClick(world);
//     return;
//   }
//   CommitText();
//   while (GetCharPressed() != 0) {
//   } // drop keys typed before the click
//   activeText = TakeText(world); // existing text under the mouse?
//   if (activeText) {
//     activeText->SetEditing(true);
//     activeText->SetCursorFromClick(world);
//   } else {
//     activeText = std::make_unique<TextShape>(world);
//   }
// }

// void Canvas::UpdateText() {
//   if (activeText)
//     activeText->HandleTyping();
//   if (IsKeyPressed(KEY_ESCAPE))
//     CommitText();
// }

// void Canvas::CommitText() {
//   if (!activeText)
//     return;
//   activeText->SetEditing(false);
//   if (!activeText->Empty())
//     shapes.push_back(std::move(activeText));
//   activeText.reset(); // empty text is discarded
// }

// void Canvas::Add(std::unique_ptr<Shape> s) { shapes.push_back(std::move(s)); }
// // Draw the whole canvas
// void Canvas::Draw() const {
//   for (const auto &s : shapes)
//     s->Draw();
//   if (activeText) // the text being edited, with its blinking caret
//     activeText->Draw();
// }

// // do the boundary click check for selecting a element
// Shape *Canvas::PickAt(Vector2 p, float range) const {
//   for (auto &x : shapes) {
//     if (x->Contains(p, range))
//       return x.get();
//   }
//   return nullptr;
// }
// Shape *Canvas::BodyClickedCheck(Vector2 p) const {
//   for (auto &x : shapes) {
//     if (x->ClickedInBody(p) && IsSelected(x.get()))
//       return x.get();
//   }
//   return nullptr;
// }
// bool Canvas::IsSelected(Shape *s) const {
//   // the end is not the last element its the one past the last element
//   // so end () is returned when the find didnt get your shape
//   // and this check is what returns either true or false
//   return std::find(selected.begin(), selected.end(), s) != selected.end();
// }

// // check mouse is in the body of whole selected chunk
// bool CheckMouseINBigSelection(Vector2 p, Rectangle temp) {
//   return (p.x > temp.x && p.x < temp.x + temp.width && p.y > temp.y &&
//           p.y < temp.y + temp.height);
// }

// // whole working base here if selected element is one uses its angle otherwise
// // use the AngleForGroup which is computed down below as delAngle
// float Canvas::GetAngleForFrame() const {
//   if (selected.size() == 1)
//     return selected[0]->angle;
//   else if (selected.size() > 1) {
//     return AngleForGroup;
//   } else
//     return 0.0;
// }
// void Canvas::ClearSelected() { selected.clear(); }

// // this is small circe o on the 24 px top of the boundary of the element
// // or the group of element this func checks either you have clicked on it or not
// bool Canvas::ClickedONhandle(Vector2 worldMouse, float range) {
//   if (selected.size() == 0)
//     return false;
//   float z = 6.0 / range;
//   SelectionFrame frame(GetSelectionBounds(), z, GetAngleForFrame());
//   Vector2 halfheight_width = {frame.rect.width / 2, frame.rect.height / 2};
//   Vector2 Handle = {frame.rect.x + frame.rect.width / 2, frame.rect.y - 24 / z};
//   if (GetAngleForFrame() != 0)
//     worldMouse = RotatePoint(worldMouse,
//                              {(float)frame.rect.x + frame.rect.width / 2,
//                               (float)frame.rect.y + frame.rect.height / 2},
//                              -GetAngleForFrame());
//   float Distance = std::sqrt(std::pow(worldMouse.x - Handle.x, 2) +
//                              std::pow(worldMouse.y - Handle.y, 2));

//   if (Distance <= range) {
//     return true;
//   } else {
//     return false;
//   }
// }
// void Canvas::SetSelected(Vector2 p, bool ShiftLogic, float range) {
//   std::cout << " Check 1 " << std::endl;
//   // clicked the border to resize check
//   if (selected.size() >= 1) {
//     SelectionFrame frame(GetSelectionBounds(), 6.0f / range,
//                          GetAngleForFrame());
//     if (auto val = frame.HitEdges(p)) {
//       return;
//     }
//   }
//   if (ClickedONhandle(p, range))
//     return;
//   // cheking for multiple selections
//   if (selected.size() > 1) {
//     if (!CheckMouseINBigSelection(p, GetWholeARect()))
//       ClearSelected();
//     else
//       return;
//   }
//   // ordinary check you clicked on the border of an element
//   Shape *hitted;
//   // what if you are clicking on the selecting body this hanles that
//   if (selected.size() == 1) {
//     Arrow *res = dynamic_cast<Arrow *>(selected[0]);
//     if (res && res->HandlesAt(p, range)) {
//       SelectedArrow = res;
//       ClearSelected();
//       return;
//     }
//     if (selected[0]->ClickedInBody(p)) {
//       hitted = selected[0];
//     } else {
//       ClearSelected();
//     }
//     return;
//   }

//   hitted = PickAt(p, range);
//   std::cout << " Check 2 " << std::endl;
//   if (!hitted) {
//     if (!ShiftLogic)
//       this->ClearSelected();
//     return;
//   } else if (ShiftLogic) {
//     if (IsSelected(hitted))
//       selected.erase(std::remove(selected.begin(), selected.end(), hitted),
//                      selected.end());

//     else
//       selected.push_back(hitted);
//   } else {
//     ClearSelected();
//     selected.push_back(hitted);
//   }
// }

// // this will give a rectangle enclosing all selected shapes
// Rectangle Canvas::GetWholeARect() const {
//   float minX = selected[0]->GetVisualBounds().x;
//   float maxX =
//       selected[0]->GetVisualBounds().x + selected[0]->GetVisualBounds().width;
//   float minY = selected[0]->GetVisualBounds().y;
//   float maxY =
//       selected[0]->GetVisualBounds().y + selected[0]->GetVisualBounds().height;
//   for (auto &x : selected) {
//     if (x->GetVisualBounds().x + x->GetVisualBounds().width > maxX)
//       maxX = x->GetVisualBounds().x + x->GetVisualBounds().width;
//     if (x->GetVisualBounds().x < minX)
//       minX = x->GetVisualBounds().x;
//     if (x->GetVisualBounds().y + x->GetVisualBounds().height > maxY)
//       maxY = x->GetVisualBounds().y + x->GetVisualBounds().height;
//     if (x->GetVisualBounds().y < minY)
//       minY = x->GetVisualBounds().y;
//   }
//   return {minX, minY, maxX - minX, maxY - minY};
// }

// // the rectangle with the 4 bounds
// void Canvas::DrawRectangleWiththeBounds(Rectangle Bounds, float zoom,
//                                         float angle) const {
//   // const Color SEL = {150, 145, 255, 255};
//   // Color windowColor = {18, 18, 18, 255};
//   Rectangle r = Bounds;
//   // Vector2 center = {r.x+r.width/2 , r.y+r.height/2};
//   // // DrawRectangleLinesEx(r, 1.5f / zoom, SEL);
//   // RecatngleShape border({.x = r.x, .y = r.y},
//   //                       {.x = r.x + r.width, .y = r.y + r.height});
//   // border.angle = selected[0]->angle;
//   // border.Draw();
//   // Vector2 pts = RotatePoint(Handle,center,  selected[0]->angle);
//   // DrawCircleLinesEx(Handle,5,1, SEL );
//   // const float size = 6.0f / zoom; // 8 screen pixels, in world units
//   // Vector2 corners[4] = {{r.x, r.y},
//   //                       {r.x + r.width, r.y},
//   //                       {r.x, r.y + r.height},
//   //                       {r.x + r.width, r.y + r.height}};
//   // for (Vector2 c : corners) {
//   //   Rectangle h = {c.x - size / 2, c.y - size / 2, size, size};
//   //   DrawRectangleRounded(h, 0.3f, 4,
//   //                        windowColor); // fill hides the frame line under it
//   //   DrawRectangleRoundedLines(h, 0.3, 4, SEL);
//   // }
//   const Color SEL = Theme::SELECTION_STROKE;
//   const Color windowColor = Theme::CANVAS_BG;
//   const float size = 7.5f / zoom;
//   const float strokeW = 1.5f / zoom;
//   const float handleStrokeW = 1.25f / zoom;
//   const float hw = r.width / 2, hh = r.height / 2;
//   const Vector2 c = {r.x + hw, r.y + hh};
//   // this is the rgl component thing  its similar to the camera used it for
//   // rotating the boundary primary one with the handle Save the current 2D world
//   rlPushMatrix();
//   // move the specified portion to the frame origin to 0,0
//   rlTranslatef(c.x, c.y, 0);
//   // now the things which are in frame rotate them
//   rlRotatef(angle, 0, 0, 1);
//   // afterwards the screen frame center is 0,0
//   // so you draw thinsg using the hh which is half height and hw half width
//   // everything below is in LOCAL coordinates, (0,0) = frame center
//   DrawRectangleLinesEx({-hw, -hh, r.width, r.height}, strokeW, SEL);

//   Vector2 corners[4] = {{-hw, -hh}, {hw, -hh}, {-hw, hh}, {hw, hh}};
//   for (Vector2 p : corners) {
//     Rectangle h = {p.x - size / 2, p.y - size / 2, size, size};
//     DrawRectangleRounded(h, 0.25f, 4, windowColor);
//     DrawRectangleRoundedLinesEx(h, 0.25f, 4, handleStrokeW, SEL);
//   }
//   const float rotRadius = 5.0f / zoom;
//   const float rotOffset = 24.0f / zoom;
//   Vector2 rot = {0, -hh - rotOffset}; // rotation handle, above top edge
//   DrawLineEx({0, -hh}, {0, -hh - rotOffset + rotRadius}, handleStrokeW, SEL);
//   DrawCircleV(rot, rotRadius, windowColor);
//   DrawRing(rot, rotRadius - handleStrokeW * 0.5f,
//            rotRadius + handleStrokeW * 0.5f, 0.0f, 360.0f, 24, SEL);
//   // save the frame in the original world
//   rlPopMatrix();
// }

// // draws plane boundary or call the shape with the 4 separate edges
// void Canvas::DrawBoundaries(float zoom) const {
//   if (selected.size() == 0)
//     return;
//   const Color SEL = Theme::SELECTION_STROKE;
//   const float PAD = 6.0f / zoom;
//   float thickness = 1.5f / zoom;
//   Arrow *res = nullptr;
//   if (selected.size() == 1)
//     res = dynamic_cast<Arrow *>(selected[0]);
//   if (res) {
//     res->DrawHandlesofArrow();
//   }
//   SelectionFrame frame(GetSelectionBounds(), zoom, GetAngleForFrame());
//   DrawRectangleWiththeBounds(frame.GetRect(), zoom, GetAngleForFrame());
//   // this portion manually draws the inner boundaries when you selectd more than
//   // one thing its necessary to roatte them with the angle of the shape other
//   // wise in group rotation this will roatate separately
//   if (selected.size() > 1) {
//     for (auto &s : selected) {
//       Rectangle b = s->GetBounds();
//       Rectangle bound = {b.x - PAD, b.y - PAD, b.width + 2 * PAD,
//                          b.height + 2 * PAD};
//       Vector2 center = {bound.x + (bound.width) / 2,
//                         bound.y + (bound.height) / 2};
//       Vector2 TopLeft = RotatePoint({bound.x, bound.y}, center, s->angle),
//               TopRight = RotatePoint({bound.x + bound.width, bound.y}, center,
//                                      s->angle);
//       Vector2 DownLeft = RotatePoint({bound.x, bound.y + bound.height}, center,
//                                      s->angle),
//               DownRight =
//                   RotatePoint({bound.x + bound.width, bound.y + bound.height},
//                               center, s->angle);
//       DrawLineEx(TopLeft, TopRight, thickness, SEL);
//       DrawLineEx(DownLeft, DownRight, thickness, SEL);
//       DrawLineEx(TopLeft, DownLeft, thickness, SEL);
//       DrawLineEx(TopRight, DownRight, thickness, SEL);
//     }
//   }
// }
// // NOTE THAT GetVisualBounds is the bound that is considering the roatation
// // rectangle or shape is enclosed in it or not this part runs that will tell
// // wether SelectionMarquee is enclsoing the shape completely or not
// void Canvas::CheckForEnclosingShapes(Rectangle temp) {
//   if (temp.width == 0 || temp.height == 0)
//     return;
//   selected.clear();
//   for (auto &x : shapes) {
//     Rectangle shapeBounds = x->GetVisualBounds();
//     if (temp.x <= shapeBounds.x &&
//         temp.x + temp.width >= shapeBounds.width + shapeBounds.x &&
//         temp.y <= shapeBounds.y &&
//         temp.height + temp.y >= shapeBounds.height + shapeBounds.y)
//       selected.push_back(x.get());
//   }
// }

// void Canvas::MoveAllSelectedTogether(Vector2 p) {
//   std::vector<Vector2> locs = LocationOfEachElementInbounds();
//   int x = 0;
//   for (auto &s : selected) {
//     Vector2 newPos = {p.x + locs[x].x, p.y + locs[x].y};
//     s->MoveElement(newPos);
//     x++;
//   }
// }

// // used in moving when more than one shapes
// std::vector<Vector2> Canvas::LocationOfEachElementInbounds() {
//   std::vector<Vector2> ans;
//   // dont use GetVisualBounds here otherwise the movement of the selected part
//   // will go on in inccraesing the height somehow i dont knwo Y
//   Rectangle temp = GetWholeARect();
//   for (auto &s : selected) {
//     ans.push_back(
//         Vector2{s->GetBounds().x - temp.x, s->GetBounds().y - temp.y});
//   }
//   return ans;
// }

// // a merged rectagle merging two given rectangles
// Rectangle Canvas::GetUnionRectangleCAn(Rectangle a, Rectangle b) const {

//   return {std::min(a.x, b.x), std::min(a.y, b.y),
//           std::max(a.x + a.width, b.x + b.width) - std::min(a.x, b.x),
//           std::max(a.y + a.height, b.y + b.height) - std::min(a.y, b.y)};
// }

// // complete world
// Rectangle Canvas::GetWorldBound() const {
//   Rectangle temp;
//   if (shapes.size() == 0)
//     return {0, 0, 0, 0};
//   temp = shapes[0]->GetVisualBounds();
//   for (auto &s : shapes) {
//     temp = GetUnionRectangleCAn(temp, s->GetVisualBounds());
//   }
//   return temp;
// }

// void Canvas::DrawMiniMap(float miniZoom) const {
//   for (const auto &s : shapes) {
//     s->DrawMiniMap(miniZoom, Theme::MINIMAP_SHAPE_FILL);
//   }
// }

// uint64_t Canvas::GetMiniMapDigest() const {
//   uint64_t h = 14695981039346656037ULL;
//   auto mix = [&](uint64_t v) {
//     h ^= v;
//     h *= 1099511628211ULL;
//   };
//   auto mixFloat = [&](float f) {
//     uint32_t bits = 0;
//     std::memcpy(&bits, &f, sizeof(bits));
//     mix(bits);
//   };
//   mix((uint64_t)shapes.size());
//   for (const auto &s : shapes) {
//     mix((uint64_t)s->GetId());
//     Rectangle vb = s->GetVisualBounds();
//     mixFloat(vb.x);
//     mixFloat(vb.y);
//     mixFloat(vb.width);
//     mixFloat(vb.height);
//     mixFloat(s->angle);
//   }
//   return h;
// }

// Rectangle Canvas::GetSelectionBounds() const {
//   if (selected.size() == 1)
//     return selected[0]->GetBounds();
//   else if (selected.size() > 1) {
//     if (mode == Mode::Rotate)
//       return CopyFrame;
//     return GetWholeARect();
//   } else
//     return {0, 0, 0, 0};
// }
// // this will run after the check when you have clicked on the boundaries
// // what this function does stores the original shapes both incase of the stroke
// // using the BeginResize that works only for the Stroke and {} otherwise and
// // here made the vector that has the Rectangle OG shape of every selected shape
// // calculate the clicking diff the one i mentioned latter
// // and change the mod
// bool Canvas::BeginResize(Vector2 worldMouse, float zoom) {

//   if (selected.size() > 0) {
//     SelectionFrame newFrame(GetSelectionBounds(), zoom, GetAngleForFrame());
//     int val = newFrame.HitEdges(worldMouse);
//     // necesaries copies are made inorder to do correct resizing and rotation
//     if (val != 0) {
//       CopyOfShapes.clear();
//       for (auto &s : selected) {
//         CopyOfShapes.push_back(s->GetBounds());
//         s->BeginResize();
//       }
//       edges = val;
//       Rectangle Element = GetSelectionBounds();
//       startBounds = Element;
//       // used for roatation
//       FixedCenter = {Element.x + Element.width / 2,
//                      Element.y + Element.height / 2};
//       float ex = (edges & SelectionFrame::LEFT) ? Element.x
//                                                 : Element.x + Element.width;
//       float ey = (edges & SelectionFrame::TOP) ? Element.y
//                                                : Element.y + Element.height;
//       // since the stroing of the shapes is in local points its the roatation
//       // angle that make them look roatated so inordder to accoomodate correct
//       // calculation you have to unroatte the mouse the same angle
//       worldMouse = RotatePoint(worldMouse, FixedCenter, -GetAngleForFrame());
//       Grab = {worldMouse.x - ex, worldMouse.y - ey};
//       mode = Mode::Resize;
//       return true;
//     } else
//       return false;
//   } else
//     return false;
// }
// void Canvas::UpdateResize(Vector2 worldMouse) {
//   if (mode != Mode::Resize)
//     return;
//   // you need to find the exact point to start increasing the height
//   // what this compensation do is that when you click the blue border .. this
//   // effect will do like the click is on the edge of the shape so you feel no
//   // change in the shape when clicked otherwise you ll witness a sudden change
//   // in the dimensions of element
//   // the Same reason to unroatate the mouse because you will always do
//   // calculation in loccal not rotated version
//   Vector2 p = worldMouse;
//   if (GetAngleForFrame() != 0) {
//     p = RotatePoint(p, FixedCenter, -GetAngleForFrame());
//   }

//   p = {p.x - Grab.x, p.y - Grab.y};
//   // the new rectangle with the updated shape
//   Rectangle Nrect = SelectionFrame::ApplyResizing(startBounds, edges, p);
//   // at the very start of resizing when you click you must must have the
//   // OG xs ys and height and width because you need the ratio that will make the
//   // shape draw right in right proporrion this single piece will work even if
//   // one is selected or more than one
//   float OriginalWidth = startBounds.width != 0 ? startBounds.width : 1;
//   float OriginalHeight = startBounds.height != 0 ? startBounds.height : 1;

//   for (size_t i = 0; i < selected.size(); i++) {
//     // one element original at the start one
//     Rectangle element = CopyOfShapes[i];
//     // the left point x | <-- |
//     float newPointX = (element.x - startBounds.x) / OriginalWidth;
//     // the right point | ->|
//     float newPointX2 =
//         (element.x + element.width - startBounds.x) / OriginalWidth;
//     // top
//     float newPointY = (element.y - startBounds.y) / OriginalHeight;
//     // bottom
//     float newPointY2 =
//         (element.y + element.height - startBounds.y) / OriginalHeight;
//     // calculated where the point will lie in the new rectangle shape
//     // remember you found the ratio in the start
//     // suppose that x lies at 50% of width in the OG rectangle and 30% of height
//     // in order to  fit that in the new rectangle that same point must be drawn
//     // at the exact ratio in the new rectangle
//     // x origin of rectangle in new space is
//     // newShape.x + ratio * width of newShape
//     float x0 = Nrect.x + newPointX * Nrect.width,
//           x1 = Nrect.x + newPointX2 * Nrect.width;
//     float y0 = Nrect.y + newPointY * Nrect.height,
//           y1 = Nrect.y + newPointY2 * Nrect.height;

//     // rotat6ion accomnodation part here
//     // *WHAT THIS DO ...
//     // this fix avoids teh shape to roam of bubbles when you try to rotate a
//     // shape basically after resizing you get a new center in order to get
//     // correct results you have to roatate it also to FixedCenter which is OG
//     // shapes center OR OG groups center
//     Vector2 Localcenter = {x0 + (x1 - x0) / 2, y0 + (y1 - y0) / 2};
//     Vector2 width_height = {x1 - x0, y1 - y0};
//     Localcenter = RotatePoint(Localcenter, FixedCenter, GetAngleForFrame());
//     x0 = Localcenter.x - width_height.x / 2;
//     y0 = Localcenter.y - width_height.y / 2;
//     // **after this the center is roatated or translated using the center and
//     // the radii built new LOCAL shape ans call resizing here the biggest catch
//     // is that you must allow the -ve width and height they will flip the
//     // rectangle horizontally or vertically raylib does this so no need to think
//     // of the flipping logic
//     selected[i]->SetBounds(
//         {x0, y0, width_height.x, width_height.y}); // signed box
//   }
// }
// // when you done resizing change the mod
// void Canvas::EndResize() { mode = Mode::None; }

// // Rotation Part
// bool Canvas::BeginRotation(Vector2 worldMouse, float range) {
//   if (selected.size() == 0)
//     return false;
//   if (ClickedONhandle(worldMouse, range)) {
//     if (selected.size() > 1) {
//       // all the necessary Group or shape info needed in order to make correct
//       // roattion
//       CopyFrame = GetWholeARect();
//       Rectangle temp = GetSelectionBounds();
//       CenterOftheSelectedFrame = {temp.x + temp.width / 2,
//                                   temp.y + temp.height / 2};
//       Vector2 d = {worldMouse.x - CenterOftheSelectedFrame.x,
//                    worldMouse.y - CenterOftheSelectedFrame.y};
//       MouseAngleAtStart = std::atan2(d.y, d.x) * RAD2DEG + 90;
//       // stroing ecnter of each shape
//       CentersOfEverySelected.clear();
//       AngleOfEveryShape.clear();
//       for (auto &s : selected) {
//         Vector2 center = {s->GetBounds().x + s->GetBounds().width / 2,
//                           s->GetBounds().y + s->GetBounds().height / 2};
//         CentersOfEverySelected.push_back(center);
//         AngleOfEveryShape.push_back(s->angle);
//       }
//     }
//     mode = Mode::Rotate;
//     return true;
//   } else {
//     mode = Mode::None;
//     return false;
//   }
// }
// void Canvas::UpdateAngle(Vector2 worldMouse) {
//   if (selected.size() == 0)
//     return;
//   Vector2 mouse = worldMouse;
//   if (selected.size() == 1) {
//     Rectangle temp = GetSelectionBounds();
//     Vector2 center = {temp.x + temp.width / 2, temp.y + temp.height / 2};
//     Vector2 d = {mouse.x - center.x, mouse.y - center.y};
//     selected[0]->angle = std::atan2(d.y, d.x) * RAD2DEG + 90;
//   } else {
//     Vector2 d = {mouse.x - CenterOftheSelectedFrame.x,
//                  mouse.y - CenterOftheSelectedFrame.y};
//     float Angle1 = std::atan2(d.y, d.x) * RAD2DEG + 90;
//     float delAngle = Angle1 - MouseAngleAtStart;
//     AngleForGroup = delAngle;
//     // loop over the array rotate the center of every shape about the Center of
//     // selection frame and add delta andle to their angle
//     for (size_t i = 0; i < selected.size(); i++) {
//       Vector2 Ncenter = CentersOfEverySelected[i];
//       Ncenter = RotatePoint(Ncenter, CenterOftheSelectedFrame, delAngle);
//       float Nangle = AngleOfEveryShape[i] + delAngle;
//       selected[i]->angle = Nangle;
//       selected[i]->ChangeCenterOfShape(Ncenter);
//     }
//   }
// }
// void Canvas::EndRotation() {
//   mode = Mode::None;
//   AngleForGroup = 0;
// }