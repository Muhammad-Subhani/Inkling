#include "../include/Bar.h"
#include "../include/Fonts.h"
#include <cstddef>
#include <memory>
#include <raylib.h>
#include <utility>

Bar::Bar(Vector2 pos, float width, float height)
    : BoundedShape(pos, Vector2{pos.x + width, pos.y + height}) {
  roundness =
      ToolbarConfig::TOOLBAR_RADIUS /
      ((2 * ToolbarConfig::TOOLBAR_PADDING + ToolbarConfig::TOOL_BTN_SIZE) /
       2.0f);
}

void Bar::Draw() const {
  Theme::DrawFloatingPanel(bound, ToolbarConfig::TOOLBAR_RADIUS);

  // Horizontal divider between Select (V) and Rectangle (R)
  if (allButtons.size() > 2) {
    float divY = (allButtons[1]->GetOrigin().y + allButtons[1]->getheight() +
                  allButtons[2]->GetOrigin().y) *
                 0.5f;
    float inset = ToolbarConfig::TOOLBAR_PADDING + 6.0f;
    DrawLineEx({bound.x + inset, divY}, {bound.x + bound.width - inset, divY},
               1.0f, Theme::PANEL_SEPARATOR);
  }

  // Draw buttons
  for (const auto &item : allButtons) {
    item->Draw();
  }

  // Draw tooltip for hovered button on top of all elements
  for (const auto &item : allButtons) {
    if (item->IsHovered() && !item->GetTooltip().empty()) {
      const Font &font = AppFonts::UiRegular();
      float fontSize = 12.0f;
      Vector2 textSz =
          MeasureTextEx(font, item->GetTooltip().c_str(), fontSize, 0.0f);
      float padX = 8.0f;
      float padY = 4.0f;
      float ttWidth = textSz.x + 2 * padX;
      float ttHeight = textSz.y + 2 * padY;
      float ttX = bound.x + bound.width + 10.0f;
      float ttY = item->GetOrigin().y + (item->getheight() - ttHeight) / 2.0f;
      Rectangle ttRec = {ttX, ttY, ttWidth, ttHeight};
      DrawRectangleRounded(ttRec, 0.35f, 6, Theme::PANEL_BG);
      DrawRectangleRoundedLinesEx(ttRec, 0.35f, 6, 1.0f, Theme::PANEL_BORDER);
      DrawTextEx(font, item->GetTooltip().c_str(), {ttX + padX, ttY + padY},
                 fontSize, 0.0f, Theme::PANEL_TEXT);
      break;
    }
  }
}

void Bar::LayoutUpdate() {
  if (allButtons.empty())
    return;
  float pad = ToolbarConfig::TOOLBAR_PADDING;
  float gap = ToolbarConfig::BUTTON_GAP;
  float divExtra =
      (allButtons.size() > 2) ? ToolbarConfig::TOOL_DIVIDER_EXTRA : 0.0f;
  float btnH = allButtons[0]->getheight();
  float btnW = allButtons[0]->getWitdh();

  bound.height = allButtons.size() * btnH + (allButtons.size() - 1) * gap +
                 divExtra + 2 * pad;
  bound.width = 2 * pad + btnW;
  roundness = ToolbarConfig::TOOLBAR_RADIUS / (bound.width / 2.0f);

  for (size_t i = 0; i < allButtons.size(); i++) {
    float extra = (i >= 2) ? divExtra : 0.0f;
    allButtons[i]->setOrigin(
        Vector2{bound.x + pad, bound.y + pad + (i * (btnH + gap)) + extra});
  }
}

void Bar::SetPosition(Vector2 pos) {
  bound.x = pos.x;
  bound.y = pos.y;
  LayoutUpdate();
}

void Bar::Add(std::unique_ptr<Button> S) {
  allButtons.push_back(std::move(S));
  LayoutUpdate();
}

bool Bar::UpdateState(Vector2 mouse) {
  bool anyHovered = false;
  for (auto &p : allButtons) {
    p->isHovered(mouse);
    if (p->IsHovered())
      anyHovered = true;
  }
  return anyHovered; // the cursor is set once per frame by the caller
}
// void Bar::UpdateState(Vector2 mouse) {
//   bool anyHovered = false;
//   for (auto &p : allButtons) {
//     p->isHovered(mouse);
//     if (p->IsHovered()) {
//       anyHovered = true;
//     }
//   }
//   if (anyHovered) {
//     SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
//   } else {
//     SetMouseCursor(MOUSE_CURSOR_DEFAULT);
//   }
// }

void Bar::SetWhichButtonPressed() {
  for (size_t i = 0; i < allButtons.size(); i++) {
    if (i != (size_t)pressed)
      allButtons[i]->ChangeIsPressedStatus(0);
    else
      allButtons[i]->ChangeIsPressedStatus(1);
  }
}

void Bar::SelectAbutton(Vector2 mousePos) {
  if (mousePos.x >= bound.x && mousePos.x <= bound.x + bound.width &&
      mousePos.y >= bound.y && mousePos.y <= bound.y + bound.height) {
    for (size_t i = 0; i < allButtons.size(); i++) {
      if (mousePos.x >= allButtons[i]->GetOrigin().x &&
          mousePos.x <=
              allButtons[i]->GetOrigin().x + allButtons[i]->getWitdh() &&
          mousePos.y >= allButtons[i]->GetOrigin().y &&
          mousePos.y <=
              allButtons[i]->GetOrigin().y + allButtons[i]->getheight()) {
        ChangePressed(i);
        break;
      }
    }
  }
}

Vector2 Bar::GetOrigin() const { return Vector2{bound.x, bound.y}; }
Vector2 Bar::GetDimension() const { return Vector2{bound.width, bound.height}; }
