#include "../include/Fonts.h"
#include <vector>

namespace {
Font g_uiRegular{};
Font g_uiMedium{};
Font g_uiSemiBold{};
Font g_canvasText{};
Font g_canvasTextBold{};

bool g_ownsUiRegular = false;
bool g_ownsUiMedium = false;
bool g_ownsUiSemiBold = false;
bool g_ownsCanvasText = false;
bool g_ownsCanvasTextBold = false;

std::vector<int> BuildCodepoints() {
  std::vector<int> cps;
  cps.reserve(128);
  for (int cp = 32; cp <= 126; ++cp) {
    cps.push_back(cp);
  }
  cps.push_back(0x00B7); // middle dot '·'
  cps.push_back(0x2212); // minus sign '−'
  return cps;
}

bool LoadFontAsset(const char *path, int baseSize, Font &outFont) {
  if (!FileExists(path)) {
    return false;
  }
  std::vector<int> cps = BuildCodepoints();
  Font loaded = LoadFontEx(path, baseSize, cps.data(), (int)cps.size());
  if (loaded.texture.id == 0 || loaded.glyphCount <= 0) {
    return false;
  }
  GenTextureMipmaps(&loaded.texture);
  SetTextureFilter(loaded.texture, TEXTURE_FILTER_TRILINEAR);
  outFont = loaded;
  return true;
}

void UnloadIfOwned(Font &f, bool &owned) {
  if (owned && f.texture.id != 0) {
    UnloadFont(f);
    f = {};
    owned = false;
  }
}
} // namespace

void AppFonts::Load() {
  g_ownsUiRegular = LoadFontAsset(
      "assets/Fonts/Inter/static/Inter_18pt-Regular.ttf", 36, g_uiRegular);
  if (!g_ownsUiRegular)
    g_uiRegular = GetFontDefault();

  g_ownsUiMedium = LoadFontAsset(
      "assets/Fonts/Inter/static/Inter_18pt-Medium.ttf", 36, g_uiMedium);
  if (!g_ownsUiMedium)
    g_uiMedium = g_uiRegular;

  g_ownsUiSemiBold = LoadFontAsset(
      "assets/Fonts/Inter/static/Inter_18pt-SemiBold.ttf", 40, g_uiSemiBold);
  if (!g_ownsUiSemiBold)
    g_uiSemiBold = g_uiMedium;

  g_ownsCanvasText = LoadFontAsset(
      "assets/Fonts/Caveat/static/Caveat-Regular.ttf", 64, g_canvasText);
  if (!g_ownsCanvasText)
    g_canvasText = GetFontDefault();

  g_ownsCanvasTextBold = LoadFontAsset(
      "assets/Fonts/Caveat/static/Caveat-Bold.ttf", 64, g_canvasTextBold);
  if (!g_ownsCanvasTextBold)
    g_canvasTextBold = g_canvasText;
}

void AppFonts::Unload() {
  UnloadIfOwned(g_uiRegular, g_ownsUiRegular);
  UnloadIfOwned(g_uiMedium, g_ownsUiMedium);
  UnloadIfOwned(g_uiSemiBold, g_ownsUiSemiBold);
  UnloadIfOwned(g_canvasText, g_ownsCanvasText);
  UnloadIfOwned(g_canvasTextBold, g_ownsCanvasTextBold);
}

const Font &AppFonts::UiRegular() { return g_uiRegular; }
const Font &AppFonts::UiMedium() { return g_uiMedium; }
const Font &AppFonts::UiSemiBold() { return g_uiSemiBold; }
const Font &AppFonts::CanvasText() { return g_canvasText; }
const Font &AppFonts::CanvasTextBold() { return g_canvasTextBold; }
