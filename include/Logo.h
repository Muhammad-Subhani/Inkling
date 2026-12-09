#pragma once
#include <raylib.h>

class Logo {
  Texture2D texture{};
  Rectangle bounds{};
  float iconSize = 18.0f;

public:
  explicit Logo(Texture2D pencilIcon);
  ~Logo() = default;

  Logo(const Logo &) = delete;
  Logo &operator=(const Logo &) = delete;

  void Draw() const;
  bool Contains(Vector2 point) const;
  Rectangle GetBounds() const { return bounds; }
  void Unload() {}
};
