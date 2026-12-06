#pragma once
#include "BoundedShape.h"
#include <iostream>
#include <memory>
#include <raylib.h>
enum class ShapeType { Rect, Ellipse, Diamond, SelectionMarquee, Line };
// returns Shape (not BoundedShape): Line is a Shape, not a BoundedShape
std::unique_ptr<Shape> MakeShape(ShapeType t, Vector2 a, Vector2 b);
