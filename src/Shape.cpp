#include "../include/Shape.h"
#include <cmath>
int Shape::nextId = 0;
Shape::Shape() : _id(nextId++) {};
float Shape::GetDistance(Vector2 a, Vector2 b) {
  return std::sqrt(std::pow(b.x - a.x, 2) + std::pow(b.y - a.y, 2));
}
