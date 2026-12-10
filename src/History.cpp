#include "../include/History.h"
#include <algorithm>
#include <utility>

namespace {
int FindById(const ShapeList &shapes, int id) {
  for (size_t i = 0; i < shapes.size(); i++)
    if (shapes[i]->GetId() == id)
      return (int)i;
  return -1;
}

// Make the list match one side of the edit (before or after).
// Always inserts a CLONE so the command can be replayed again later.
void Apply(ShapeList &shapes, const Edit &e, bool toBefore) {
  const std::unique_ptr<Shape> &target = toBefore ? e.before : e.after;
  int at = FindById(shapes, e.id);

  if (!target) { // that side means "shape doesn't exist"
    if (at >= 0)
      shapes.erase(shapes.begin() + at);
    return;
  }
  if (at >= 0) {
    shapes[at] = target->Clone(); // same slot, z-order preserved
  } else {
    size_t i = std::min(e.index, shapes.size());
    shapes.insert(shapes.begin() + i, target->Clone());
  }
}
} // namespace

void Command::Undo(ShapeList &shapes) const {
  for (auto it = edits.rbegin(); it != edits.rend(); ++it)
    Apply(shapes, *it, true);
}

void Command::Redo(ShapeList &shapes) const {
  for (const Edit &e : edits)
    Apply(shapes, e, false);
}

void History::Push(Command c) {
  if (c.Empty())
    return;
  redo_.clear();
  undo_.push_back(std::move(c));
  if (undo_.size() > MAX_ENTRIES)
    undo_.pop_front();
}

bool History::Undo(ShapeList &shapes) {
  if (undo_.empty())
    return false;
  undo_.back().Undo(shapes);
  redo_.push_back(std::move(undo_.back()));
  undo_.pop_back();
  return true;
}

bool History::Redo(ShapeList &shapes) {
  if (redo_.empty())
    return false;
  redo_.back().Redo(shapes);
  undo_.push_back(std::move(redo_.back()));
  redo_.pop_back();
  return true;
}

void History::Clear() {
  undo_.clear();
  redo_.clear();
}