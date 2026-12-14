#pragma once
#include <raylib.h>

class AppFonts {
public:
  static void Load();
  static void Unload();

  static const Font &UiRegular();
  static const Font &UiMedium();
  static const Font &UiSemiBold();
  static const Font &CanvasText();
  static const Font &CanvasTextBold();
};
