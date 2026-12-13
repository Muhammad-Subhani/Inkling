#pragma once
#include <raylib.h>
#include <string>

class BottomPanel {
public:
  enum class Part { None, Panel, Border, Body, Width, Delete };
  struct Hit {
    Part part = Part::None;
    int index = -1;
  };

  explicit BottomPanel(float scale = 1.0f);

  void Draw() const;                  // call after EndMode2D()
  void UpdateHover(Vector2 p);        // update hover state for subtle button feedback
  bool Contains(Vector2 p) const;     // for IsPointOverUI
  Hit HitTest(Vector2 p) const;       // no state change
  Hit HandleClick(Vector2 p);         // hit test + updates selection state
  void SetToolName(const std::string &name) { toolName = name; }
  void SetTool(int tool){this->tool = tool;};
  void SetVisible(bool v) { visible = v; }
  bool IsVisible() const { return visible; }
  Color GetBorderColor() const;
  void SetBorderColor(Color c); // highlight the swatch matching a shape's colour
  Color GetBodyColor() const;         // alpha 0 means "none"
  int GetWidthIndex() const { return selWidth; }
  void DrawToolGlyph(Vector2 c) const;
  void SetBodyColor(Color c);
  void SetFillEnabled(bool e) { fillEnabled = e; }
  float GetWidthValue() const;        // thickness of the selected option
  void SetWidthValue(float t);        // highlight the option matching a shape's thickness
  void SetWidthEnabled(bool e) { widthEnabled = e; } // false for text

private:
  float scale;
  std::string toolName = "Rectangle";
  int selBorder = 4, selBody = 1, selWidth = 1;
  int tool = 0;
  bool visible = false; // only shown while exactly one shape is selected
  bool fillEnabled = true;
  bool widthEnabled = true;
  Hit hover{};
  float EffectiveScale() const;
  Rectangle PanelRect() const;
  Vector2 Origin() const;
  Vector2 P(float x, float y) const;  // design-space -> screen
  Vector2 BorderPos(int i) const;
  Vector2 BodyPos(int i) const;
  Vector2 WidthPos(int i) const;
  Vector2 DeletePos() const;
  void DrawTrash(Vector2 c) const;
};  