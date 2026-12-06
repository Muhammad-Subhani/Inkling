#pragma once
#include "Shape.h"
#include <cstddef>
#include <raylib.h>
#include <string>

class TextShape : public Shape
{
public:
  explicit TextShape(Vector2 pos, float size = 24);

  void Draw() const override;
  Rectangle GetBounds() const override;
  bool Contains(Vector2 p) const override;
  bool ClickedInBody(Vector2 p) const override;
  void MoveElement(Vector2 topLeft) override;

  // editing
  void HandleTyping();
  void SetCursorFromClick(Vector2 p); // caret goes to the character boundary closest to the click
  bool Empty() const { return text_.empty(); }
  void SetEditing(bool e) { editing_ = e; }

private:
  static bool Pressed(int key);
  size_t cursor_ = 0;
  std::string text_;
  Vector2 pos_;
  float size_;
  bool editing_ = true;
};