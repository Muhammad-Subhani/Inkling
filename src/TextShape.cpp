#include "../include/TextShape.h"
#include "../include/Fonts.h"
#include "rlgl.h"
#include <algorithm>
#include <cmath>
#include <raylib.h>

namespace {
constexpr float CAVEAT_SPACING = 0.0f;
}

TextShape::TextShape(Vector2 pos, float size) : pos_(pos), size_(size) {}

std::unique_ptr<Shape> TextShape::Clone() const {
  auto c = std::make_unique<TextShape>(*this);
  c->editing_ = false; // a restored shape must not show a blinking caret
  return c;
}

void TextShape::DrawMiniMap(float /*miniZoom*/, Color fillColor) const {
  if (text_.empty())
    return;
  Rectangle r = GetBounds();
  Vector2 c = {r.x + r.width * 0.5f, r.y + r.height * 0.5f};
  float minDim = std::min(r.width, r.height);
  float roundness =
      (minDim > 0.0f) ? std::min(0.35f, 4.0f / (minDim * 0.5f)) : 0.0f;
  rlPushMatrix();
  rlTranslatef(c.x, c.y, 0.0f);
  rlRotatef(angle, 0.0f, 0.0f, 1.0f);
  DrawRectangleRounded({-r.width * 0.5f, -r.height * 0.5f, r.width, r.height},
                       roundness, 6, fillColor);
  rlPopMatrix();
}

bool TextShape::Pressed(int key) {
  return IsKeyPressed(key) || IsKeyPressedRepeat(key);
}

Vector2 TextShape::ToLocal(Vector2 p) const {
  if (angle == 0.0f)
    return p;
  Rectangle b = GetBounds();
  return Rotate(p, {b.x + b.width / 2, b.y + b.height / 2}, -angle);
}

void TextShape::Draw() const {
  const Font &font = AppFonts::CanvasText();
  Rectangle b = GetBounds();
  Vector2 center = {b.x + b.width / 2.0f, b.y + b.height / 2.0f};
  if (angle == 0.0f) {
    DrawTextEx(font, text_.c_str(), pos_, size_, CAVEAT_SPACING, color);
  } else {
    // rotate around the bounds' center (same pivot every other shape uses)
    DrawTextPro(font, text_.c_str(), center, {b.width / 2.0f, b.height / 2.0f},
                angle, size_, CAVEAT_SPACING, color);
  }
  if (editing_ && std::fmod(GetTime(), 1.0) < 0.5) {
    float w =
        MeasureTextEx(font, text_.substr(0, cursor_).c_str(), size_,
                      CAVEAT_SPACING)
            .x;
    Vector2 top = {pos_.x + w + 2.0f, pos_.y};
    Vector2 bottom = {top.x, pos_.y + b.height};
    if (angle != 0.0f) {
      top = Rotate(top, center, angle);
      bottom = Rotate(bottom, center, angle);
    }
    DrawLineEx(top, bottom, 2.0f, color);
  }
}

void TextShape::HandleTyping() {
  int c;
  while ((c = GetCharPressed()) != 0)
    if (c >= 32 && c <= 126) {
      text_.insert(cursor_, 1, (char)c);
      cursor_++;
    }

  if (Pressed(KEY_BACKSPACE) && cursor_ > 0) {
    text_.erase(cursor_ - 1, 1);
    cursor_--;
  }
  if (Pressed(KEY_DELETE) && cursor_ < text_.size())
    text_.erase(cursor_, 1);
  if (Pressed(KEY_LEFT) && cursor_ > 0)
    cursor_--;
  if (Pressed(KEY_RIGHT) && cursor_ < text_.size())
    cursor_++;
  if (IsKeyPressed(KEY_HOME))
    cursor_ = 0;
  if (IsKeyPressed(KEY_END))
    cursor_ = text_.size();
}

void TextShape::SetCursorFromClick(Vector2 p) {
  const Font &font = AppFonts::CanvasText();
  p = ToLocal(p);
  float x = p.x - pos_.x;
  size_t best = 0;
  float bestDist = std::fabs(x);
  for (size_t i = 1; i <= text_.size(); i++) {
    float w =
        MeasureTextEx(font, text_.substr(0, i).c_str(), size_, CAVEAT_SPACING)
            .x;
    float d = std::fabs(x - w);
    if (d < bestDist) {
      bestDist = d;
      best = i;
    }
  }
  cursor_ = best;
}

// unrotated box: the frame/selection code rotates it by `angle` itself
Rectangle TextShape::GetBounds() const {
  const Font &font = AppFonts::CanvasText();
  Vector2 sz = MeasureTextEx(font, text_.c_str(), size_, CAVEAT_SPACING);
  return {pos_.x, pos_.y, std::max(sz.x, 10.0f), std::max(sz.y, size_)};
}

// axis-aligned box around the rotated text (minimap, marquee, group bounds)
Rectangle TextShape::GetVisualBounds() const {
  Rectangle b = GetBounds();
  if (angle == 0.0f)
    return b;
  Vector2 c = {b.x + b.width / 2, b.y + b.height / 2};
  Vector2 pts[4] = {Rotate({b.x, b.y}, c, angle),
                    Rotate({b.x + b.width, b.y}, c, angle),
                    Rotate({b.x, b.y + b.height}, c, angle),
                    Rotate({b.x + b.width, b.y + b.height}, c, angle)};
  float minX = pts[0].x, maxX = pts[0].x, minY = pts[0].y, maxY = pts[0].y;
  for (const Vector2 &p : pts) {
    minX = std::min(minX, p.x);
    maxX = std::max(maxX, p.x);
    minY = std::min(minY, p.y);
    maxY = std::max(maxY, p.y);
  }
  return {minX, minY, maxX - minX, maxY - minY};
}

// range lets the eraser / selection be a bit forgiving; 0 = exact box
bool TextShape::Contains(Vector2 p, float range) const {
  Rectangle b = GetBounds();
  Rectangle r = {b.x - range, b.y - range, b.width + 2 * range,
                 b.height + 2 * range};
  return CheckCollisionPointRec(ToLocal(p), r);
}

bool TextShape::ClickedInBody(Vector2 p) const { return Contains(p, 0.0f); }

void TextShape::MoveElement(Vector2 topLeft) { pos_ = topLeft; }

void TextShape::ChangeCenterOfShape(Vector2 nCenter) {
  Rectangle b = GetBounds();
  pos_ = {nCenter.x - b.width / 2, nCenter.y - b.height / 2};
}

void TextShape::BeginResize() {
  origSize_ = size_;
  origBounds_ = GetBounds();
}

// Text can't be stretched, so a resize becomes a font-size change.
// rect is the signed box Canvas::UpdateResize computes (its center is already
// where the shape's center should be, even when rotated). Whichever dimension
// changed more decides the scale, so edge drags and corner drags both work.
void TextShape::SetBounds(Rectangle rect) {
  float ow = std::max(origBounds_.width, 1.0f);
  float oh = std::max(origBounds_.height, 1.0f);
  float sw = std::fabs(rect.width) / ow;
  float sh = std::fabs(rect.height) / oh;
  float scale = (std::fabs(sw - 1.0f) > std::fabs(sh - 1.0f)) ? sw : sh;
  size_ = std::clamp(origSize_ * scale, 8.0f, 512.0f);
  ChangeCenterOfShape({rect.x + rect.width / 2, rect.y + rect.height / 2});
}
// #include "../include/TextShape.h"
// #include "../include/Fonts.h"
// #include "rlgl.h"
// #include <algorithm>
// #include <cmath>
// #include <raylib.h>

// namespace {
// constexpr float CAVEAT_SPACING = 0.0f;
// }

// TextShape::TextShape(Vector2 pos, float size) : pos_(pos), size_(size) {}

// void TextShape::DrawMiniMap(float /*miniZoom*/, Color fillColor) const {
//   if (text_.empty())
//     return;
//   Rectangle r = GetBounds();
//   Vector2 c = {r.x + r.width * 0.5f, r.y + r.height * 0.5f};
//   float minDim = std::min(r.width, r.height);
//   float roundness =
//       (minDim > 0.0f) ? std::min(0.35f, 4.0f / (minDim * 0.5f)) : 0.0f;
//   rlPushMatrix();
//   rlTranslatef(c.x, c.y, 0.0f);
//   rlRotatef(angle, 0.0f, 0.0f, 1.0f);
//   DrawRectangleRounded({-r.width * 0.5f, -r.height * 0.5f, r.width, r.height},
//                        roundness, 6, fillColor);
//   rlPopMatrix();
// }

// bool TextShape::Pressed(int key) {
//   return IsKeyPressed(key) || IsKeyPressedRepeat(key);
// }

// Vector2 TextShape::ToLocal(Vector2 p) const {
//   if (angle == 0.0f)
//     return p;
//   Rectangle b = GetBounds();
//   return Rotate(p, {b.x + b.width / 2, b.y + b.height / 2}, -angle);
// }

// void TextShape::Draw() const {
//   const Font &font = AppFonts::CanvasText();
//   Rectangle b = GetBounds();
//   Vector2 center = {b.x + b.width / 2.0f, b.y + b.height / 2.0f};
//   if (angle == 0.0f) {
//     DrawTextEx(font, text_.c_str(), pos_, size_, CAVEAT_SPACING, color);
//   } else {
//     // rotate around the bounds' center (same pivot every other shape uses)
//     DrawTextPro(font, text_.c_str(), center, {b.width / 2.0f, b.height / 2.0f},
//                 angle, size_, CAVEAT_SPACING, color);
//   }
//   if (editing_ && std::fmod(GetTime(), 1.0) < 0.5) {
//     float w =
//         MeasureTextEx(font, text_.substr(0, cursor_).c_str(), size_,
//                       CAVEAT_SPACING)
//             .x;
//     Vector2 top = {pos_.x + w + 2.0f, pos_.y};
//     Vector2 bottom = {top.x, pos_.y + b.height};
//     if (angle != 0.0f) {
//       top = Rotate(top, center, angle);
//       bottom = Rotate(bottom, center, angle);
//     }
//     DrawLineEx(top, bottom, 2.0f, color);
//   }
// }

// void TextShape::HandleTyping() {
//   int c;
//   while ((c = GetCharPressed()) != 0)
//     if (c >= 32 && c <= 126) {
//       text_.insert(cursor_, 1, (char)c);
//       cursor_++;
//     }

//   if (Pressed(KEY_BACKSPACE) && cursor_ > 0) {
//     text_.erase(cursor_ - 1, 1);
//     cursor_--;
//   }
//   if (Pressed(KEY_DELETE) && cursor_ < text_.size())
//     text_.erase(cursor_, 1);
//   if (Pressed(KEY_LEFT) && cursor_ > 0)
//     cursor_--;
//   if (Pressed(KEY_RIGHT) && cursor_ < text_.size())
//     cursor_++;
//   if (IsKeyPressed(KEY_HOME))
//     cursor_ = 0;
//   if (IsKeyPressed(KEY_END))
//     cursor_ = text_.size();
// }

// void TextShape::SetCursorFromClick(Vector2 p) {
//   const Font &font = AppFonts::CanvasText();
//   p = ToLocal(p);
//   float x = p.x - pos_.x;
//   size_t best = 0;
//   float bestDist = std::fabs(x);
//   for (size_t i = 1; i <= text_.size(); i++) {
//     float w =
//         MeasureTextEx(font, text_.substr(0, i).c_str(), size_, CAVEAT_SPACING)
//             .x;
//     float d = std::fabs(x - w);
//     if (d < bestDist) {
//       bestDist = d;
//       best = i;
//     }
//   }
//   cursor_ = best;
// }

// // unrotated box: the frame/selection code rotates it by `angle` itself
// Rectangle TextShape::GetBounds() const {
//   const Font &font = AppFonts::CanvasText();
//   Vector2 sz = MeasureTextEx(font, text_.c_str(), size_, CAVEAT_SPACING);
//   return {pos_.x, pos_.y, std::max(sz.x, 10.0f), std::max(sz.y, size_)};
// }

// // axis-aligned box around the rotated text (minimap, marquee, group bounds)
// Rectangle TextShape::GetVisualBounds() const {
//   Rectangle b = GetBounds();
//   if (angle == 0.0f)
//     return b;
//   Vector2 c = {b.x + b.width / 2, b.y + b.height / 2};
//   Vector2 pts[4] = {Rotate({b.x, b.y}, c, angle),
//                     Rotate({b.x + b.width, b.y}, c, angle),
//                     Rotate({b.x, b.y + b.height}, c, angle),
//                     Rotate({b.x + b.width, b.y + b.height}, c, angle)};
//   float minX = pts[0].x, maxX = pts[0].x, minY = pts[0].y, maxY = pts[0].y;
//   for (const Vector2 &p : pts) {
//     minX = std::min(minX, p.x);
//     maxX = std::max(maxX, p.x);
//     minY = std::min(minY, p.y);
//     maxY = std::max(maxY, p.y);
//   }
//   return {minX, minY, maxX - minX, maxY - minY};
// }

// // range lets the eraser / selection be a bit forgiving; 0 = exact box
// bool TextShape::Contains(Vector2 p, float range) const {
//   Rectangle b = GetBounds();
//   Rectangle r = {b.x - range, b.y - range, b.width + 2 * range,
//                  b.height + 2 * range};
//   return CheckCollisionPointRec(ToLocal(p), r);
// }

// bool TextShape::ClickedInBody(Vector2 p) const { return Contains(p, 0.0f); }

// void TextShape::MoveElement(Vector2 topLeft) { pos_ = topLeft; }

// void TextShape::ChangeCenterOfShape(Vector2 nCenter) {
//   Rectangle b = GetBounds();
//   pos_ = {nCenter.x - b.width / 2, nCenter.y - b.height / 2};
// }

// void TextShape::BeginResize() {
//   origSize_ = size_;
//   origBounds_ = GetBounds();
// }

// // Text can't be stretched, so a resize becomes a font-size change.
// // rect is the signed box Canvas::UpdateResize computes (its center is already
// // where the shape's center should be, even when rotated). Whichever dimension
// // changed more decides the scale, so edge drags and corner drags both work.
// void TextShape::SetBounds(Rectangle rect) {
//   float ow = std::max(origBounds_.width, 1.0f);
//   float oh = std::max(origBounds_.height, 1.0f);
//   float sw = std::fabs(rect.width) / ow;
//   float sh = std::fabs(rect.height) / oh;
//   float scale = (std::fabs(sw - 1.0f) > std::fabs(sh - 1.0f)) ? sw : sh;
//   size_ = std::clamp(origSize_ * scale, 8.0f, 512.0f);
//   ChangeCenterOfShape({rect.x + rect.width / 2, rect.y + rect.height / 2});
// }