#pragma once
#include <raylib.h>

// Bottom-right Undo / Redo buttons, same panel style as the toolbar and the
// zoom indicator. Icons are drawn with lines, so no image assets are needed.
class UndoRedoPanel {
public:
  enum class Action { None, Undo, Redo };

  // Must match ZoomIndicator's height (16px font + 2 * 8px padding = 32).
  static constexpr float WIDTH = 58.0f;
  static constexpr float HEIGHT = 32.0f;

  void UpdateLayout();
  // Call every frame. Returns the action if a live button was clicked.
  Action Update(Vector2 mouse, bool canUndo, bool canRedo);
  void Draw() const;
  bool Contains(Vector2 p) const;
  // true when the mouse is over an enabled button (for the hand cursor)
  bool IsClickable() const { return hot_ != -1 && enabled_[hot_]; }

private:
  Rectangle bounds_{};
  Rectangle btn_[2]{}; // 0 = undo, 1 = redo
  float hover_[2] = {0.0f, 0.0f};
  bool enabled_[2] = {false, false};
  int hot_ = -1; // button under the mouse, enabled or not
};