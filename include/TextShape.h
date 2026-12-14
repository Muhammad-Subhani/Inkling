#pragma once
#include "Shape.h"
#include <cstddef>
#include <raylib.h>
#include <string>

class TextShape : public Shape {
public:
  explicit TextShape(Vector2 pos, float size = 24);

  // ---- Shape interface (matches main's Shape.h) ----
  void Draw() const override;
  void DrawMiniMap(float miniZoom, Color fillColor) const override;
  bool HasStroke() const override { return false; }
  Rectangle GetBounds() const override;
  Rectangle GetVisualBounds() const override; // rotation-aware box
  bool Contains(Vector2 p, float range) const override;
  bool ClickedInBody(Vector2 p) const override;
  void MoveElement(Vector2 topLeft) override;
  void ChangeCenterOfShape(Vector2 nCenter) override; // group rotation
  void BeginResize() override;             // snapshot font size + bounds
  void SetBounds(Rectangle rect) override; // resizing scales the font size

  // ---- editing ----
  void HandleTyping();
  void SetCursorFromClick(
      Vector2 p); // caret goes to the char boundary closest to the click
  bool Empty() const { return text_.empty(); }
  void SetEditing(bool e) { editing_ = e; }
  const std::string &GetText() const { return text_; }
  Vector2 GetPos() const { return pos_; }
  float GetFontSize() const { return size_; }
  void SetText(const std::string &t) {
    text_ = t;
    cursor_ = t.size();
    editing_ = false;
  }

private:
  static bool Pressed(int key);
  Vector2
  ToLocal(Vector2 p) const; // undo the shape's rotation on a world point
  size_t cursor_ = 0;
  std::string text_;
  Vector2 pos_;
  float size_;
  bool editing_ = true;
  // snapshot taken by BeginResize so scaling is always relative to the start
  float origSize_ = 24;
  Rectangle origBounds_{};
};
