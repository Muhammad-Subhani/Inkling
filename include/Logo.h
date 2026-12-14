#pragma once
#include <raylib.h>
#include <string>

class Logo {
  Texture2D texture{};
  Rectangle bounds{};
  float iconSize = 18.0f;
  bool editing = false;
  std::string boardName = "Untitled Board";
  void DrawRectONText(Rectangle rect) const;

public:
  void RecalculateBounds();
  std::string buffer = boardName;
  explicit Logo(Texture2D pencilIcon);
  ~Logo() = default;
  Logo(const Logo &) = delete;
  Logo &operator=(const Logo &) = delete;
  void BeginEditing() {
    buffer = boardName;
    editing = true;
  };
  void EndEditing() { editing = false; };
  void SetBoardName(std::string &str) { boardName = str; };
  bool IsEditing() const { return editing; }
  void HitAtText(Vector2 p);
  std::string &GetBoardName() { return boardName; }
  void Draw() const;
  bool Contains(Vector2 point) const;
  Rectangle GetBounds() const { return bounds; }
  void Unload() {}
  void SetBoardName(const std::string &name);
};
