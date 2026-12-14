#include "../include/MiniMap.h"
#include "../include/Canvas.h"
#include "../include/Theme.h"
#include <algorithm>
#include <cmath>
#include <raylib.h>

namespace {
constexpr float MINIMAP_INNER_PAD = 12.0f;

bool RectApproxEq(Rectangle a, Rectangle b) {
  return std::fabs(a.x - b.x) < 1e-3f && std::fabs(a.y - b.y) < 1e-3f &&
         std::fabs(a.width - b.width) < 1e-3f &&
         std::fabs(a.height - b.height) < 1e-3f;
}
} // namespace

MiniMap::MiniMap(Vector2 cords, float height, float width) {
  miniWindow = {cords.x, cords.y, width, height};
}

MiniMap::~MiniMap() { Unload(); }

void MiniMap::Unload() {
  if (cacheTarget.id != 0) {
    UnloadRenderTexture(cacheTarget);
    cacheTarget = {};
  }
}

void MiniMap::Update(const Canvas &canvas, const Camera2D &camera,
                     Vector2 &Camera_Target) {
  Vector2 TopLeft = GetScreenToWorld2D({0.0f, 0.0f}, camera);
  Vector2 BottomRight = GetScreenToWorld2D(
      {(float)GetScreenWidth(), (float)GetScreenHeight()}, camera);
  viewport = {TopLeft.x, TopLeft.y, BottomRight.x - TopLeft.x,
              BottomRight.y - TopLeft.y};

  AllShapes = canvas.GetWorldBound();
  UnionWindow = canvas.Empty()
                    ? viewport
                    : canvas.GetUnionRectangleCAn(viewport, AllShapes);

  float usableW = std::max(1.0f, miniWindow.width - 2.0f * MINIMAP_INNER_PAD);
  float usableH = std::max(1.0f, miniWindow.height - 2.0f * MINIMAP_INNER_PAD);
  float unionW = std::max(1.0f, UnionWindow.width);
  float unionH = std::max(1.0f, UnionWindow.height);

  Vector2 minioffset = {miniWindow.x + miniWindow.width * 0.5f,
                        miniWindow.y + miniWindow.height * 0.5f};
  Vector2 miniTarget = {UnionWindow.x + UnionWindow.width * 0.5f,
                        UnionWindow.y + UnionWindow.height * 0.5f};
  float Zoom = std::min(usableW / unionW, usableH / unionH);

  miniCam.offset = minioffset;
  miniCam.target = miniTarget;
  miniCam.zoom = Zoom;
  miniCam.rotation = 0.0f;

  Vector2 mouse = GetMousePosition();
  if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && IsPointINMinimap(mouse)) {
    tempPoints = mouse;
    draggingNav = true;
    Camera_Target = GetScreenToWorld2D(mouse, miniCam);
  } else if (draggingNav && IsMouseButtonDown(MOUSE_LEFT_BUTTON) &&
             (mouse.x != tempPoints.x && mouse.y != tempPoints.y)) {
    Camera_Target = GetScreenToWorld2D(mouse, miniCam);
  } else if (!IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
    draggingNav = false;
  }

  uint64_t digest = canvas.GetMiniMapDigest();
  if (digest != lastDigest || !RectApproxEq(viewport, lastViewport) ||
      !RectApproxEq(UnionWindow, lastUnion) ||
      std::fabs(miniCam.zoom - lastMiniZoom) > 1e-6f) {
    needsRedraw = true;
    lastDigest = digest;
    lastViewport = viewport;
    lastUnion = UnionWindow;
    lastMiniZoom = miniCam.zoom;
  }
}

bool MiniMap::IsPointINMinimap(Vector2 p) const {
  return CheckCollisionPointRec(p, miniWindow);
}

void MiniMap::Draw(const Canvas &canvas) const {
  int texW = std::max(1, (int)std::round(miniWindow.width));
  int texH = std::max(1, (int)std::round(miniWindow.height));
  if (cacheTarget.id == 0 || cacheTarget.texture.width != texW ||
      cacheTarget.texture.height != texH) {
    if (cacheTarget.id != 0) {
      UnloadRenderTexture(cacheTarget);
    }
    cacheTarget = LoadRenderTexture(texW, texH);
    if (cacheTarget.id != 0) {
      SetTextureFilter(cacheTarget.texture, TEXTURE_FILTER_BILINEAR);
    }
    needsRedraw = true;
  }

  if (needsRedraw && cacheTarget.id != 0) {
    Camera2D localCam = miniCam;
    localCam.offset = {miniWindow.width * 0.5f, miniWindow.height * 0.5f};

    BeginTextureMode(cacheTarget);
    ClearBackground(BLANK);
    BeginMode2D(localCam);

    canvas.DrawMiniMap(localCam.zoom);

    float minDim = std::min(viewport.width, viewport.height);
    float cornerWorld = 4.0f / std::max(localCam.zoom, 1e-4f);
    float vpRoundness =
        (minDim > 0.0f) ? std::clamp(cornerWorld / (minDim * 0.5f), 0.0f, 1.0f)
                        : 0.0f;
    DrawRectangleRounded(viewport, vpRoundness, 8,
                         Theme::MINIMAP_VIEWPORT_FILL);
    DrawRectangleRoundedLinesEx(viewport, vpRoundness, 8,
                                1.5f / std::max(localCam.zoom, 1e-4f),
                                Theme::MINIMAP_VIEWPORT_BORDER);

    EndMode2D();
    EndTextureMode();
    needsRedraw = false;
  }

  Theme::DrawFloatingPanel(miniWindow, Theme::PANEL_RADIUS);

  if (cacheTarget.id != 0) {
    BeginScissorMode((int)miniWindow.x + 2, (int)miniWindow.y + 2,
                     (int)miniWindow.width - 4, (int)miniWindow.height - 4);
    Rectangle src = {0.0f, 0.0f, (float)cacheTarget.texture.width,
                     -(float)cacheTarget.texture.height};
    DrawTextureRec(cacheTarget.texture, src, {miniWindow.x, miniWindow.y},
                   WHITE);
    EndScissorMode();
  }

  DrawRectangleRoundedLinesEx(
      miniWindow, Theme::RoundnessFor(miniWindow, Theme::PANEL_RADIUS),
      Theme::PANEL_SEGMENTS, 1.0f, Theme::PANEL_BORDER);
}

void MiniMap::SetHeightOFMiniScreen(Vector2 p) {
  miniWindow.x = p.x;
  miniWindow.y = p.y;
}
