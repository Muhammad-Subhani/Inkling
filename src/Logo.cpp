#include "../include/Logo.h"
#include "../include/Fonts.h"
#include "../include/Theme.h"
#include <raylib.h>

namespace {
constexpr const char *LOGO_TITLE = "Inkling";
constexpr const char *BOARD_TITLE = "Untitled board";

constexpr float LOGO_HEIGHT = 48.0f;
constexpr float LOGO_ICON_SIZE = 18.0f;
constexpr float LOGO_FONT_SIZE = 17.5f;
constexpr float BOARD_FONT_SIZE = 13.5f;
constexpr float PADDING_X = 16.0f;
constexpr float ICON_TO_TITLE_GAP = 10.0f;
constexpr float SEP_GAP = 12.0f;
constexpr float SEP_WIDTH = 1.0f;
constexpr float SEP_HEIGHT = 18.0f;
} // namespace

Logo::Logo(Texture2D pencilIcon) : texture(pencilIcon), iconSize(LOGO_ICON_SIZE) {
  Vector2 titleSize =
      MeasureTextEx(AppFonts::UiSemiBold(), LOGO_TITLE, LOGO_FONT_SIZE, 0.0f);
  Vector2 boardSize =
      MeasureTextEx(AppFonts::UiRegular(), BOARD_TITLE, BOARD_FONT_SIZE, 0.0f);

  float totalWidth = PADDING_X * 2.0f + iconSize + ICON_TO_TITLE_GAP +
                     titleSize.x + SEP_GAP * 2.0f + SEP_WIDTH + boardSize.x;

  bounds = {Theme::EDGE_MARGIN, Theme::EDGE_MARGIN, totalWidth, LOGO_HEIGHT};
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
  Vector2 titleSize = MeasureTextEx(titleFont, LOGO_TITLE, LOGO_FONT_SIZE, 0.0f);
  DrawTextEx(titleFont, LOGO_TITLE,
             {x, bounds.y + (bounds.height - titleSize.y) / 2.0f},
             LOGO_FONT_SIZE, 0.0f, Theme::PANEL_TEXT);
  x += titleSize.x + SEP_GAP;

  float sepY = bounds.y + (bounds.height - SEP_HEIGHT) / 2.0f;
  DrawRectangleRec({x, sepY, SEP_WIDTH, SEP_HEIGHT}, Theme::PANEL_SEPARATOR);
  x += SEP_WIDTH + SEP_GAP;

  const Font &boardFont = AppFonts::UiRegular();
  Vector2 boardSize = MeasureTextEx(boardFont, BOARD_TITLE, BOARD_FONT_SIZE, 0.0f);
  DrawTextEx(boardFont, BOARD_TITLE,
             {x, bounds.y + (bounds.height - boardSize.y) / 2.0f},
             BOARD_FONT_SIZE, 0.0f, Theme::PANEL_TEXT_MUTED);
}

bool Logo::Contains(Vector2 point) const {
  return CheckCollisionPointRec(point, bounds);
}
