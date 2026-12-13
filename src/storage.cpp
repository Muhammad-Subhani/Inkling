#include "../include/Arrow.h"
#include "../include/Canvas.h"
#include "../include/Diamond.h"
#include "../include/Ellipse.h"
#include "../include/Line.h"
#include "../include/RectangleShape.h"
#include "../include/Shape.h"
#include "../include/Stroke.h"
#include "../include/TextShape.h"
#include "../include/json.hpp"
#include <iostream>
#include <memory>
#include <nfd.h>
#include <raylib.h>
#include <string>
#include <vector>
// NFD_Init starts the dialog backend of operating system not opens one
bool InitDialogs() { return NFD_Init() == NFD_OKAY; }
// ends that backend
void QuitDialogs() { return NFD_Quit(); }
using json = nlohmann::json;
// a helper to store the vector of stroke points
// void to_json(json &j, const Vector2 &v) { j = json{v.x, v.y}; }
// a drop down that has possible types of extention for file saving
static nfdu8filteritem_t kFilters[1] = {{"Inkling board", "json"}};
json ShapeToJson(const Shape &s) {
  json j;
  j["angle"] = s.angle;
  j["thickness"] = s.GetThickness();
  Color col = s.GetColor();
  j["color"] = {col.r, col.g, col.b, col.a};
  Color fill = s.GetFill();
  j["fill"] = {fill.r, fill.g, fill.b, fill.a};
  if (const auto *res = dynamic_cast<const Arrow *>(&s)) {
    Vector2 start = res->GetStartingPoint();
    Vector2 mid = res->GetMidPoints();
    Vector2 end = res->GetEndPoints();
    j["type"] = "arrow";
    j["start"] = {start.x, start.y};
    j["mid"] = {mid.x, mid.y};
    j["end"] = {end.x, end.y};
    j["length"] = res->GetLength();

  } else if (const auto *res = dynamic_cast<const Stroke *>(&s)) {
    j["type"] = "stroke";
    json pts = json::array();
    for (const Vector2 &p : res->GetStrokePoints())
      pts.push_back({p.x, p.y});
    j["points"] = pts;
  } else if (const auto *res = dynamic_cast<const TextShape *>(&s)) {
    Vector2 pos = res->GetPos();
    j["type"] = "text";
    j["text"] = res->GetText();
    j["pos"] = {pos.x, pos.y};
    j["size"] = res->GetFontSize();
  } else if (auto *res = dynamic_cast<const RecatngleShape *>(&s)) {
    Rectangle temp = res->GetBounds();
    j["bound"] = {temp.x, temp.y, temp.width, temp.height};

    j["type"] = "rect";
  } else if (auto *res = dynamic_cast<const Ellipse *>(&s)) {
    Rectangle temp = res->GetBounds();
    j["bound"] = {temp.x, temp.y, temp.width, temp.height};

    j["type"] = "ellipse";
  } else if (auto *res = dynamic_cast<const Diamond *>(&s)) {
    Rectangle temp = res->GetBounds();
    j["bound"] = {temp.x, temp.y, temp.width, temp.height};

    j["type"] = "diamond";
  }

  else if (const auto *res = dynamic_cast<const Line *>(&s)) {
    j["type"] = "line";
    Vector2 a = res->GetA(), b = res->GetB();
    j["a"] = {a.x, a.y};
    j["b"] = {b.x, b.y};
  }
  if (!j.contains("type"))
    return json();
  return j;
}
bool SaveBoard(const Canvas &c, const std::string &title, const char *path) {
  json j;
  j["version"] = 1;
  j["title"] = title;
  j["shapes"] = json::array();
  for (const auto &s : c.GetShapes()) {
    json one = ShapeToJson(*s);
    if (!one.is_null())
      j["shapes"].push_back(one);
  }
  std::string text = j.dump(2);
  return SaveFileText(path, text.data());
}
static Vector2 VectorfromJson(const json &v) {
  return {v.at(0).get<float>(), v.at(1).get<float>()};
}
static Color GetColorFromJson(const json &v) {
  // raylibs color store bytes that why you do conversion
  return {(unsigned char)v.at(0).get<int>(), (unsigned char)v.at(1).get<int>(),
          (unsigned char)v.at(2).get<int>(), (unsigned char)v.at(3).get<int>()};
}
static void ApplyCommon(Shape &s, const json &j) {
  s.angle = j.value("angle", 0.0f);
  s.SetThickness(j.value("thickness", 2.0f));
  if (j.contains("color"))
    s.SetColor(GetColorFromJson(j["color"]));
  if (j.contains("fill") && s.CanFill())
    s.SetFill(GetColorFromJson(j["fill"]));
}
std::unique_ptr<Shape> ShapeFromJson(const json &j) {
  std::string type = j.value("type", "");
  std::unique_ptr<Shape> s;
  if (type == "rect" || type == "ellipse" || type == "diamond") {
    const auto &b = j.at("bound");
    float x = b.at(0), y = b.at(1), w = b.at(2), h = b.at(3);
    ShapeType t = type == "rect"      ? ShapeType::Rect
                  : type == "ellipse" ? ShapeType::Ellipse
                                      : ShapeType::Diamond;
    s = MakeShape(t, {x, y}, {x + w, y + h});
  } else if (type == "arrow") {
    auto a = std::make_unique<Arrow>(VectorfromJson(j.at("start")),
                                     VectorfromJson(j.at("end")));
    a->ChangeMid(VectorfromJson(j.at("mid")));
    a->ChangeLength(j.value("length", 22.0f));
    s = std::move(a);
  } else if (type == "line") {
    s = std::make_unique<Line>(VectorfromJson(j.at("a")),
                               VectorfromJson(j.at("b")));
  } else if (type == "stroke") {
    std::vector<Vector2> points;
    for (auto &p : j.at("points"))
      points.push_back({p[0], p[1]});
    auto stroke = std::make_unique<Stroke>(points);
    s = std::move(stroke);
  } else if (type == "text") {

    auto t = std::make_unique<TextShape>(VectorfromJson(j.at("pos")),
                                         j.value("size", 24.0f));
    t->SetText(j.at("text").get<std::string>()); // new, see below
    s = std::move(t);
  } else {
    return nullptr; // unknown type: skip it
  }
  ApplyCommon(*s, j);
  return s;
}
void LoadBoard(const json &j, Canvas &c, std::string &title) {
  std::string newTitle = j.at("title").get<std::string>();
  std::vector<std::unique_ptr<Shape>> shapes;
  for (const auto &obj : j.at("shapes")) {
    auto res = ShapeFromJson(obj);
    if (res)
      shapes.push_back(std::move(res));
  }
  c.ChangeShapesVec(shapes);
  title = newTitle;
}
// this is used to protect the app from malstructured file
// raylib functiions checking wether the files exists
// then nlohmann convert that file into JSON
bool LoadBoardFromFile(Canvas &c, std::string &title, const char *path) {
  if (!FileExists(path))
    return false;
  char *text = LoadFileText(path);
  if (!text)
    return false;
  json j = json::parse(text, nullptr, false);
  UnloadFileText(text);
  if (j.is_discarded())
    return false;
  try {
    LoadBoard(j, c, title);
  } catch (const std::exception &) {
    return false;
  }
  return true;
}
std::string SelectFileToOpen() {
  // when you open the dialog box you have three states
  // eitther error occuered or you did cancel or you picked the thing
  // stores the path of picked file in the character array
  nfdu8char_t *FileName = nullptr;
  nfdresult_t res = NFD_OpenDialogU8(&FileName, kFilters, 1, nullptr);
  if (res == NFD_ERROR)
    std::cerr << NFD_GetError() << "\n";
  if (res != NFD_OKAY)
    return "";
  std::string resStr = FileName;
  NFD_FreePathU8(FileName);
  return resStr;
}
std::string SelectFileToSave(const std::string &defaultName) {
  nfdu8char_t *out = nullptr;
  nfdresult_t r =
      NFD_SaveDialogU8(&out, kFilters, 1, nullptr, defaultName.c_str());
  if (r == NFD_ERROR)
    std::cerr << NFD_GetError() << "\n";
  if (r != NFD_OKAY)
    return "";
  std::string path = out;
  NFD_FreePathU8(out);
  if (path.size() < 5 || path.compare(path.size() - 5, 5, ".json") != 0)
    path += ".json";
  return path;
}
