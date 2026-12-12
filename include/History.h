#pragma once
#include "Shape.h"
#include <cstddef>
#include <deque>
#include <memory>
#include <vector>

using ShapeList = std::vector<std::unique_ptr<Shape>>;

// One shape going from state A to state B.
//   before == nullptr  -> the shape did not exist (it was added)
//   after  == nullptr  -> the shape no longer exists (it was erased)
//   both set           -> move / resize / rotate / text edit / arrow handle
// Shapes are matched by GetId(); Clone() keeps the id, so this works.
struct Edit {
  int id = 0;
  size_t index = 0; // z-order slot, only used when the shape must be re-inserted
  std::unique_ptr<Shape> before;
  std::unique_ptr<Shape> after;
};

// Everything one user gesture did (one eraser drag can touch many shapes,
// one group rotate touches every selected shape). Undone/redone as a unit.
struct Command {
  std::vector<Edit> edits;
  bool Empty() const { return edits.empty(); }
  void Undo(ShapeList &shapes) const; // edits applied in reverse order
  void Redo(ShapeList &shapes) const; // edits applied in original order
};

class History {
public:
  void Push(Command c); // new action: throws away the redo branch
  bool Undo(ShapeList &shapes);
  bool Redo(ShapeList &shapes);
  bool CanUndo() const { return !undo_.empty(); }
  bool CanRedo() const { return !redo_.empty(); }
  void Clear();

private:
  static constexpr size_t MAX_ENTRIES = 200;
  std::deque<Command> undo_;
  std::deque<Command> redo_;
};