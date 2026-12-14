#include "../include/Logo.h"
#include "../include/Fonts.h"
#include "../include/Theme.h"
#include <iostream>
#include <raylib.h>

namespace {
constexpr const char *LOGO_TITLE = "Inkling";
constexpr float LOGO_HEIGHT = 48.0f;
constexpr float LOGO_ICON_SIZE = 18.0f;
constexpr float LOGO_FONT_SIZE = 20.5f;
constexpr float BOARD_FONT_SIZE = 15.5f;
constexpr float PADDING_X = 16.0f;
constexpr float ICON_TO_TITLE_GAP = 10.0f;
constexpr float SEP_GAP = 12.0f;
constexpr float SEP_WIDTH = 1.0f;
constexpr float SEP_HEIGHT = 18.0f;
} // namespace

Logo::Logo(Texture2D pencilIcon)
    : texture(pencilIcon), iconSize(LOGO_ICON_SIZE) {
  RecalculateBounds();
}
void Logo::HitAtText(Vector2 p) {
  const Font &titleFont = AppFonts::UiSemiBold();
  Vector2 titleSize =
      MeasureTextEx(titleFont, LOGO_TITLE, LOGO_FONT_SIZE, 0.0f);
  float x = bounds.x + PADDING_X + iconSize + ICON_TO_TITLE_GAP + titleSize.x +
            2 * SEP_GAP + SEP_WIDTH;
  const Font &boardFont = AppFonts::UiRegular();
  Vector2 boardSize =
      MeasureTextEx(boardFont, boardName.c_str(), BOARD_FONT_SIZE, 0.0f);

  if ((p.x >= x && p.x <= x + boardSize.x && p.y >= bounds.y &&
       p.y <= bounds.y + bounds.height)) {
    BeginEditing();
    std::cout << " yes " << std::endl;
  } else
    EndEditing();
}
void Logo::DrawRectONText(Rectangle rect) const {
  Color SEL = {150, 145, 255, 255};
  rect.x -= 2;
  rect.width += 2;
  DrawRectangleRoundedLinesEx(rect, 0.5, 1, 1.5, SEL);
}
void Logo::Draw() const {
  Theme::DrawFloatingPanel(bounds, Theme::PANEL_RADIUS);

  float x = bounds.x + PADDING_X;

  if (texture.id != 0) {
    Rectangle src = {0.0f, 0.0f, (float)texture.width, (float)texture.height};
    Rectangle dst = {x, bounds.y + (bounds.height - iconSize) / 2.0f, iconSize,
                     iconSize};
    DrawTexturePro(texture, src, dst, {0.0f, 0.0f}, 0.0f, Theme::ACCENT_STROKE);
  }
  x += iconSize + ICON_TO_TITLE_GAP;

  const Font &titleFont = AppFonts::UiSemiBold();
  Vector2 titleSize =
      MeasureTextEx(titleFont, LOGO_TITLE, LOGO_FONT_SIZE, 0.0f);
  DrawTextEx(titleFont, LOGO_TITLE,
             {x, bounds.y + (bounds.height - titleSize.y) / 2.0f},
             LOGO_FONT_SIZE, 0.0f, Theme::PANEL_TEXT);
  x += titleSize.x + SEP_GAP;

  float sepY = bounds.y + (bounds.height - SEP_HEIGHT) / 2.0f;
  DrawRectangleRec({x, sepY, SEP_WIDTH, SEP_HEIGHT}, Theme::PANEL_SEPARATOR);
  x += SEP_WIDTH + SEP_GAP;
  float originX = x;
  const Font &boardFont = AppFonts::UiRegular();
  Vector2 boardSize;
  if (!editing) {
    boardSize =
        MeasureTextEx(boardFont, boardName.c_str(), BOARD_FONT_SIZE, 0.0f);

    DrawTextEx(boardFont, boardName.c_str(),
               {x, bounds.y + (bounds.height - boardSize.y) / 2.0f},
               BOARD_FONT_SIZE, 0.0f, Theme::PANEL_TEXT_MUTED);
  }
  if (editing) {
    boardSize = MeasureTextEx(boardFont, buffer.c_str(), BOARD_FONT_SIZE, 0.0f);
    DrawTextEx(boardFont, buffer.c_str(),
               {x, bounds.y + (bounds.height - boardSize.y) / 2.0f},
               BOARD_FONT_SIZE, 0.0f, Theme::PANEL_TEXT_MUTED);
  }
  x += boardSize.x;
  if (editing) {
    DrawRectONText({originX, bounds.y, x - originX, bounds.height});
  }
}

bool Logo::Contains(Vector2 point) const {
  return CheckCollisionPointRec(point, bounds);
}
void Logo::RecalculateBounds() {
  Vector2 titleSize =
      MeasureTextEx(AppFonts::UiSemiBold(), LOGO_TITLE, LOGO_FONT_SIZE, 0.0f);
  Vector2 boardSize;

  if (!editing) {
    boardSize = MeasureTextEx(AppFonts::UiRegular(), boardName.c_str(),
                              BOARD_FONT_SIZE, 0.0f);
  }
  if (editing) {
    boardSize = MeasureTextEx(AppFonts::UiRegular(), buffer.c_str(),
                              BOARD_FONT_SIZE, 0.0f);
  }
  float totalWidth = PADDING_X * 2.0f + iconSize + ICON_TO_TITLE_GAP +
                     titleSize.x + SEP_GAP * 2.0f + SEP_WIDTH + boardSize.x;

  bounds = {Theme::EDGE_MARGIN, Theme::EDGE_MARGIN, totalWidth, LOGO_HEIGHT};
}
void Logo::SetBoardName(const std::string &name) {
  boardName = name;
  RecalculateBounds();
}
