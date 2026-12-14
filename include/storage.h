#pragma once
#include "../include/Shape.h"
#include "../include/json.hpp"
#include <string>
class Canvas; // forward declaration, no need to include Canvas.h
static nlohmann::json ShapeToJson(const Shape &s);
bool SaveBoard(const Canvas &c, const std::string &title, const char *path);
bool LoadBoard(Canvas &c, std::string &title, const char *path); // later
static std::unique_ptr<Shape> ShapeFromJson(const nlohmann::json &j);
static Vector2 VectorfromJson(const nlohmann::json &v);
static Color GetColorFromJson(const nlohmann::json &v);
static void ApplyCommon(Shape &s, const nlohmann::json &j);
std::unique_ptr<Shape> ShapeFromJson(const nlohmann::json &j);
void LoadBoard(const nlohmann::json &j, Canvas &c, std::string &title);
bool LoadBoardFromFile(Canvas &c, std::string &title, const char *path);
std::string SelectFileToOpen();
std::string SelectFileToSave(const std::string &defaultName);
bool InitDialogs();
void QuitDialogs();
