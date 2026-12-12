#include "../include/UndoRedoPanel.h"
#include "../include/Fonts.h"
#include "../include/Theme.h"
#include <raylib.h>

namespace {
constexpr float PANEL_HEIGHT = 48.0f;
constexpr float PANEL_WIDTH = 98.0f;
constexpr float PADDING = 6.0f;
constexpr float BTN_SIZE = 36.0f;
constexpr float ICON_SIZE = 18.0f;
constexpr float BTN_RADIUS = 8.0f;
} // namespace

UndoRedoPanel::UndoRedoPanel() {
  if (FileExists("assets/icons/undo.png")) {
    undoIcon = LoadTexture("assets/icons/undo.png");
    if (undoIcon.id != 0)
      SetTextureFilter(undoIcon, TEXTURE_FILTER_BILINEAR);
  }
  if (FileExists("assets/icons/redo.png")) {
    redoIcon = LoadTexture("assets/icons/redo.png");
    if (redoIcon.id != 0)
      SetTextureFilter(redoIcon, TEXTURE_FILTER_BILINEAR);
  }
  UpdateLayout();
}

UndoRedoPanel::~UndoRedoPanel() {
  if (undoIcon.id != 0)
    UnloadTexture(undoIcon);
  if (redoIcon.id != 0)
    UnloadTexture(redoIcon);
}

void UndoRedoPanel::UpdateLayout() {
  bounds = {Theme::EDGE_MARGIN,
            (float)GetScreenHeight() - PANEL_HEIGHT - Theme::EDGE_MARGIN,
            PANEL_WIDTH, PANEL_HEIGHT};
  float btnY = bounds.y + (PANEL_HEIGHT - BTN_SIZE) * 0.5f;
  undoBtnBounds = {bounds.x + PADDING, btnY, BTN_SIZE, BTN_SIZE};
  redoBtnBounds = {bounds.x + PANEL_WIDTH - PADDING - BTN_SIZE, btnY, BTN_SIZE,
                   BTN_SIZE};
}

void UndoRedoPanel::UpdateHover(Vector2 mouse) {
  hoverUndo = CheckCollisionPointRec(mouse, undoBtnBounds);
  hoverRedo = CheckCollisionPointRec(mouse, redoBtnBounds);
}

static void DrawIconButton(Rectangle btnRect, Texture2D icon, bool enabled,
                           bool hovered) {
  if (enabled && hovered) {
    DrawRectangleRounded(btnRect, Theme::RoundnessFor(btnRect, BTN_RADIUS), 8,
                         Theme::PANEL_HOVER_BG);
  }
  Color tint = enabled ? (hovered ? Theme::ICON_HOVER : Theme::ICON_IDLE)
                       : Theme::ICON_DISABLED;
  if (icon.id != 0) {
    Rectangle src = {0.0f, 0.0f, (float)icon.width, (float)icon.height};
    Rectangle dst = {btnRect.x + (btnRect.width - ICON_SIZE) * 0.5f,
                     btnRect.y + (btnRect.height - ICON_SIZE) * 0.5f,
                     ICON_SIZE, ICON_SIZE};
    DrawTexturePro(icon, src, dst, {0.0f, 0.0f}, 0.0f, tint);
  }
}

void UndoRedoPanel::Draw() const {
  Theme::DrawFloatingPanel(bounds, Theme::PANEL_RADIUS);
  DrawIconButton(undoBtnBounds, undoIcon, canUndo, hoverUndo);
  DrawIconButton(redoBtnBounds, redoIcon, canRedo, hoverRedo);

  // tooltip above the hovered button, same look as the toolbar's
  if (hoverUndo || hoverRedo) {
    const char *tip = hoverUndo ? "Undo - Ctrl+Z" : "Redo - Ctrl+Y";
    const Rectangle &btn = hoverUndo ? undoBtnBounds : redoBtnBounds;
    const Font &font = AppFonts::UiRegular();
    const float fs = 12.0f, padX = 8.0f, padY = 4.0f;
    Vector2 sz = MeasureTextEx(font, tip, fs, 0.0f);
    float w = sz.x + 2 * padX, h = sz.y + 2 * padY;
    float x = btn.x + btn.width * 0.5f - w * 0.5f;
    if (x < 8.0f)
      x = 8.0f;
    Rectangle tt = {x, bounds.y - h - 8.0f, w, h};
    DrawRectangleRounded(tt, 0.35f, 6, Theme::PANEL_BG);
    DrawRectangleRoundedLinesEx(tt, 0.35f, 6, 1.0f, Theme::PANEL_BORDER);
    DrawTextEx(font, tip, {tt.x + padX, tt.y + padY}, fs, 0.0f,
               Theme::PANEL_TEXT);
  }
}

bool UndoRedoPanel::Contains(Vector2 point) const {
  return CheckCollisionPointRec(point, bounds);
}
// #include "../include/UndoRedoPanel.h"
// #include "../include/Theme.h"
// #include <raylib.h>

// namespace {
// constexpr float PANEL_HEIGHT = 48.0f;
// constexpr float PANEL_WIDTH = 98.0f;
// constexpr float PADDING = 6.0f;
// constexpr float BTN_SIZE = 36.0f;
// constexpr float ICON_SIZE = 18.0f;
// constexpr float BTN_RADIUS = 8.0f;
// } // namespace

// UndoRedoPanel::UndoRedoPanel() {
//   if (FileExists("assets/icons/undo.png")) {
//     undoIcon = LoadTexture("assets/icons/undo.png");
//     if (undoIcon.id != 0)
//       SetTextureFilter(undoIcon, TEXTURE_FILTER_BILINEAR);
//   }
//   if (FileExists("assets/icons/redo.png")) {
//     redoIcon = LoadTexture("assets/icons/redo.png");
//     if (redoIcon.id != 0)
//       SetTextureFilter(redoIcon, TEXTURE_FILTER_BILINEAR);
//   }
//   UpdateLayout();
// }

// UndoRedoPanel::~UndoRedoPanel() {
//   if (undoIcon.id != 0)
//     UnloadTexture(undoIcon);
//   if (redoIcon.id != 0)
//     UnloadTexture(redoIcon);
// }

// void UndoRedoPanel::UpdateLayout() {
//   bounds = {Theme::EDGE_MARGIN,
//             (float)GetScreenHeight() - PANEL_HEIGHT - Theme::EDGE_MARGIN,
//             PANEL_WIDTH, PANEL_HEIGHT};
//   float btnY = bounds.y + (PANEL_HEIGHT - BTN_SIZE) * 0.5f;
//   undoBtnBounds = {bounds.x + PADDING, btnY, BTN_SIZE, BTN_SIZE};
//   redoBtnBounds = {bounds.x + PANEL_WIDTH - PADDING - BTN_SIZE, btnY, BTN_SIZE,
//                    BTN_SIZE};
// }

// void UndoRedoPanel::UpdateHover(Vector2 mouse) {
//   hoverUndo = CheckCollisionPointRec(mouse, undoBtnBounds);
//   hoverRedo = CheckCollisionPointRec(mouse, redoBtnBounds);
// }

// static void DrawIconButton(Rectangle btnRect, Texture2D icon, bool enabled,
//                            bool hovered) {
//   if (enabled && hovered) {
//     DrawRectangleRounded(btnRect, Theme::RoundnessFor(btnRect, BTN_RADIUS), 8,
//                          Theme::PANEL_HOVER_BG);
//   }
//   Color tint = enabled ? (hovered ? Theme::ICON_HOVER : Theme::ICON_IDLE)
//                        : Theme::ICON_DISABLED;
//   if (icon.id != 0) {
//     Rectangle src = {0.0f, 0.0f, (float)icon.width, (float)icon.height};
//     Rectangle dst = {btnRect.x + (btnRect.width - ICON_SIZE) * 0.5f,
//                      btnRect.y + (btnRect.height - ICON_SIZE) * 0.5f,
//                      ICON_SIZE, ICON_SIZE};
//     DrawTexturePro(icon, src, dst, {0.0f, 0.0f}, 0.0f, tint);
//   }
// }

// void UndoRedoPanel::Draw() const {
//   Theme::DrawFloatingPanel(bounds, Theme::PANEL_RADIUS);
//   DrawIconButton(undoBtnBounds, undoIcon, canUndo, hoverUndo);
//   DrawIconButton(redoBtnBounds, redoIcon, canRedo, hoverRedo);
// }

// bool UndoRedoPanel::Contains(Vector2 point) const {
//   return CheckCollisionPointRec(point, bounds);
// }
