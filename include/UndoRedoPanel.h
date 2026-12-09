#pragma once
#include <raylib.h>

class UndoRedoPanel {
  Rectangle bounds{};
  Rectangle undoBtnBounds{};
  Rectangle redoBtnBounds{};
  Texture2D undoIcon{};
  Texture2D redoIcon{};
  bool canUndo = false;
  bool canRedo = false;
  bool hoverUndo = false;
  bool hoverRedo = false;

public:
  UndoRedoPanel();
  ~UndoRedoPanel();

  UndoRedoPanel(const UndoRedoPanel &) = delete;
  UndoRedoPanel &operator=(const UndoRedoPanel &) = delete;

  void UpdateLayout();
  void UpdateHover(Vector2 mouse);
  void Draw() const;
  bool Contains(Vector2 point) const;
  bool IsAnyButtonHovered() const {
    return (canUndo && hoverUndo) || (canRedo && hoverRedo);
  }
  void SetCanUndo(bool enabled) { canUndo = enabled; }
  void SetCanRedo(bool enabled) { canRedo = enabled; }
};
