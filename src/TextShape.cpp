#include "../include/TextShape.h"
#include <algorithm>
#include <cmath>
#include <raylib.h>

TextShape::TextShape(Vector2 pos, float size) : pos_(pos), size_(size) {}

bool TextShape::Pressed(int key)
{
  return IsKeyPressed(key) || IsKeyPressedRepeat(key);
}

void TextShape::Draw() const
{
  DrawText(text_.c_str(), (int)pos_.x, (int)pos_.y, (int)size_, color);
  if (editing_ && std::fmod(GetTime(), 1.0) < 0.5)
  {
    int w = MeasureText(text_.substr(0, cursor_).c_str(), (int)size_);
    DrawRectangle((int)pos_.x + w + 2, (int)pos_.y, 2, (int)size_, color);
  }
}

void TextShape::HandleTyping()
{
  int c;
  while ((c = GetCharPressed()) != 0)
    if (c >= 32 && c <= 126)
    {
      text_.insert(cursor_, 1, (char)c);
      cursor_++;
    }

  if (Pressed(KEY_BACKSPACE) && cursor_ > 0)
  {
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

void TextShape::SetCursorFromClick(Vector2 p)
{
  float x = p.x - pos_.x;
  size_t best = 0;
  float bestDist = std::fabs(x);
  for (size_t i = 1; i <= text_.size(); i++)
  {
    float d = std::fabs(x - MeasureText(text_.substr(0, i).c_str(), (int)size_));
    if (d < bestDist)
    {
      bestDist = d;
      best = i;
    }
  }
  cursor_ = best;
}

Rectangle TextShape::GetBounds() const
{
  int w = MeasureText(text_.c_str(), (int)size_);
  return {pos_.x, pos_.y, (float)std::max(w, 10), size_};
}

bool TextShape::Contains(Vector2 p) const
{
  return CheckCollisionPointRec(p, GetBounds());
}

bool TextShape::ClickedInBody(Vector2 p) const
{
  return CheckCollisionPointRec(p, GetBounds());
}

void TextShape::MoveElement(Vector2 topLeft) { pos_ = topLeft; }