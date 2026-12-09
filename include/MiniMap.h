#pragma once
#include "./Canvas.h"
#include "raylib.h"
#include <cstdint>
#include <raylib.h>

class MiniMap {
  Rectangle miniWindow{};
  Rectangle viewport{};
  Rectangle AllShapes{};
  Rectangle UnionWindow{};
  Camera2D miniCam{};

  mutable RenderTexture2D cacheTarget{};
  mutable bool needsRedraw = true;
  uint64_t lastDigest = 0;
  Rectangle lastViewport{};
  Rectangle lastUnion{};
  float lastMiniZoom = 0.0f;
  bool draggingNav = false;
  Vector2 tempPoints;

public:
  MiniMap(Vector2 cords, float height, float width);
  ~MiniMap();

  MiniMap(const MiniMap &) = delete;
  MiniMap &operator=(const MiniMap &) = delete;

  void Update(const Canvas &canvas, const Camera2D &camera,
              Vector2 &Camera_Target);
  bool IsPointINMinimap(Vector2 p) const;
  void Draw(const Canvas &canvas) const;
  void SetHeightOFMiniScreen(Vector2 p);
  void Unload();
};
