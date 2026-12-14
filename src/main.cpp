#include "../include/Arrow.h"
#include "../include/Bar.h"
#include "../include/BottomPanel.h"
#include "../include/Button.h"
#include "../include/Canvas.h"
#include "../include/Diamond.h"
#include "../include/Ellipse.h"
#include "../include/Eraser.h"
#include "../include/Fonts.h"
#include "../include/Icons.h"
#include "../include/Line.h"
#include "../include/Logo.h"
#include "../include/MiniMap.h"
#include "../include/RectangleShape.h"
#include "../include/ShapeFactory.h"
#include "../include/Stroke.h"
#include "../include/TextShape.h"
#include "../include/Theme.h"
#include "../include/Tool.h"
#include "../include/Twinkle.h"
#include "../include/UndoRedoPanel.h"
#include "../include/ZoomIndicator.h"
#include "../include/storage.h"
#include "../include/window.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <memory>
#include <ostream>
#include <raylib.h>
#include <string>
#include <vector>
// which Tool enum value matches this shape (used for the bottom panel
// icon/name)
static int ToolOfShape(Shape *s) {
  if (dynamic_cast<RecatngleShape *>(s))
    return TOOL_RECT;
  if (dynamic_cast<Diamond *>(s))
    return TOOL_DIAMOND;
  if (dynamic_cast<Ellipse *>(s))
    return TOOL_ELLIPSE;
  if (dynamic_cast<Arrow *>(s))
    return TOOL_ARROW;
  if (dynamic_cast<Line *>(s))
    return TOOL_LINE;
  if (dynamic_cast<Stroke *>(s))
    return TOOL_PENCIL;
  if (dynamic_cast<TextShape *>(s))
    return TOOL_TEXT;
  return TOOL_SELECT;
}
// the panel is only visible while exactly one shape is selected
static void SyncBottomPanel(BottomPanel &panel, const Canvas &canvas) {
  bool one = canvas.GetSizeOfselected() == 1;
  panel.SetVisible(one);
  if (one) {
    Shape *s = canvas.GetLatestSelected();
    panel.SetTool(ToolOfShape(s));
    panel.SetBorderColor(s->GetColor()); // the shape is the source of truth
    panel.SetFillEnabled(s->CanFill());
    panel.SetBodyColor(s->GetFill());
    panel.SetWidthEnabled(s->HasStroke());
    panel.SetWidthValue(s->GetThickness());
  }
}
Rectangle GetUnionRectangle(Rectangle a, Rectangle b) {
  return {std::min(a.x, b.x), std::min(a.y, b.y),
          std::max(a.x + a.width, b.x + b.width) - std::min(a.x, b.x),
          std::max(a.y + a.height, b.y + b.height) - std::min(a.y, b.y)};
}
bool IsPointOverUI(Vector2 point, const Bar &bar, const MiniMap &miniMap,
                   const Logo &logo, const ZoomIndicator &zoomIndicator,
                   const UndoRedoPanel &undoRedoPanel,
                   const BottomPanel &panel) {
  Rectangle barRect = {bar.GetOrigin().x, bar.GetOrigin().y,
                       bar.GetDimension().x, bar.GetDimension().y};
  if (point.x >= barRect.x && point.x <= barRect.x + barRect.width &&
      point.y >= barRect.y && point.y <= barRect.y + barRect.height)
    return true;
  return CheckCollisionPointRec(point, barRect) ||
         miniMap.IsPointINMinimap(point) || logo.Contains(point) ||
         zoomIndicator.Contains(point) || panel.Contains(point) ||
         undoRedoPanel.Contains(point);
  ;
}
// state, stored once: Mode mode; unsigned edges; Rectangle startBounds; Vector2
// grabOffset;
void DrawDotGrid(const Camera2D &camera, float zoom) {
  Vector2 topLeft = GetScreenToWorld2D({0.0f, 0.0f}, camera);
  Vector2 botRight = GetScreenToWorld2D(
      {(float)GetScreenWidth(), (float)GetScreenHeight()}, camera);
  if (topLeft.x > botRight.x)
    std::swap(topLeft.x, botRight.x);
  if (topLeft.y > botRight.y)
    std::swap(topLeft.y, botRight.y);

  float spacing = Theme::DOT_GRID_BASE_SPACING;
  while (spacing * zoom < 18.0f) {
    spacing *= 2.0f;
  }

  float screenSpacing = spacing * zoom;
  float fade = std::clamp((screenSpacing - 14.0f) / 14.0f, 0.35f, 1.0f);
  Color c = Theme::DOT_GRID_COLOR;
  Color dotColor = {
      (unsigned char)(Theme::CANVAS_BG.r + (c.r - Theme::CANVAS_BG.r) * fade),
      (unsigned char)(Theme::CANVAS_BG.g + (c.g - Theme::CANVAS_BG.g) * fade),
      (unsigned char)(Theme::CANVAS_BG.b + (c.b - Theme::CANVAS_BG.b) * fade),
      255};

  float startX = std::floor(topLeft.x / spacing) * spacing;
  float startY = std::floor(topLeft.y / spacing) * spacing;
  float radius = std::clamp(1.25f / zoom, 0.4f, 4.0f);

  for (float y = startY; y <= botRight.y; y += spacing) {
    for (float x = startX; x <= botRight.x; x += spacing) {
      DrawCircleV({x, y}, radius, dotColor);
    }
  }
}

void DrawTopHint(float logoRight, float minimapLeft) {
  const char *part1 = "Hold ";
  const char *part2 = "Space";
  const char *part3 = " and drag to pan \xC2\xB7 scroll to zoom";
  constexpr float fontSize = 13.0f;

  const Font &reg = AppFonts::UiRegular();
  const Font &med = AppFonts::UiMedium();

  Vector2 sz1 = MeasureTextEx(reg, part1, fontSize, 0.0f);
  Vector2 sz2 = MeasureTextEx(med, part2, fontSize, 0.0f);
  Vector2 sz3 = MeasureTextEx(reg, part3, fontSize, 0.0f);

  float totalW = sz1.x + sz2.x + sz3.x;
  float x = ((float)GetScreenWidth() - totalW) * 0.5f;
  if (x < logoRight + 12.0f || x + totalW > minimapLeft - 12.0f) {
    return;
  }
  float y = Theme::EDGE_MARGIN + (48.0f - sz1.y) * 0.5f;

  DrawTextEx(reg, part1, {x, y}, fontSize, 0.0f, Theme::HINT_TEXT_MUTED);
  x += sz1.x;
  DrawTextEx(med, part2, {x, y}, fontSize, 0.0f, Theme::HINT_TEXT_STRONG);
  x += sz2.x;
  DrawTextEx(reg, part3, {x, y}, fontSize, 0.0f, Theme::HINT_TEXT_MUTED);
}

int main() {
  Color windowColor = Theme::CANVAS_BG;
  Window window(1280, 820, "Inkling");
  AppFonts::Load();
  SetTargetFPS(60);
  Icons icons({"assets/icons/hand.png", "assets/icons/select.png",
               "assets/icons/rectangle.png", "assets/icons/diamond.png",
               "assets/icons/ellipse.png", "assets/icons/arrow.png",
               "assets/icons/line.png", "assets/icons/pencil.png",
               "assets/icons/text.png", "assets/icons/twinkle.png",
               "assets/icons/eraser.png"});
  const std::vector<const char *> shortcuts = {"H", "V", "R", "D", "O", "A",
                                               "L", "P", "T", "K", "E"};
  const std::vector<const char *> tooltips = {
      "Hand - H",    "Select - V",     "Rectangle - R", "Diamond - D",
      "Ellipse - O", "Arrow - A",      "Line - L",      "Draw - P",
      "Text - T",    "Magic wand - K", "Eraser - E"};
  static const char *toolNames[] = {
      "Hand", "Select", "Rectangle", "Diamond", "Ellipse", "Arrow",
      "Line", "Pencil", "Text",      "Twinkle", "Eraser"};

  Canvas canvas;
  Eraser eraser;
  Twinkle twinkle;
  bool runForOneTime = 1;
  Vector2 Camera_Target = {0, 0};
  InitDialogs();
  Camera2D camera{
      {GetScreenWidth() / 2.0f, GetScreenHeight() / 2.0f}, Camera_Target, 0, 1};
  float MIN_ZOOM = 0.52f;
  float MAX_ZOOM = 10.0f;
  ShapeType current = ShapeType::Rect;
  Vector2 origin{};
  bool dragging = false;
  float MainBarX = ToolbarConfig::TOOLBAR_LEFT;
  float canvasTop = ToolbarConfig::TOP_BAR_HEIGHT;
  float canvasHeight = (float)GetScreenHeight() - canvasTop;
  float MainBarY = canvasTop + (canvasHeight - 560.0f) / 2.0f;
  Bar MainBar(Vector2{MainBarX, MainBarY});
  BottomPanel bottomPanel(1.0f);
  for (size_t i = 0; i < 11; i++) {
    auto btn =
        std::make_unique<Button>(Vector2{0, 0}, ToolbarConfig::TOOL_BTN_SIZE,
                                 ToolbarConfig::TOOL_BTN_SIZE);
    if (i < icons.Count()) {
      btn->SetIcon(icons.Get(i));
    }
    if (i < shortcuts.size()) {
      btn->SetShortcut(shortcuts[i]);
    }
    if (i < tooltips.size()) {
      btn->SetTooltip(tooltips[i]);
    }
    MainBar.Add(std::move(btn));
  }
  // Center toolbar within visible canvas area (top: 50%; transform:
  // translateY(-50%), adjusted for any top bar)
  MainBarY = canvasTop + (canvasHeight - MainBar.GetDimension().y) / 2.0f;
  MainBar.SetPosition(Vector2{MainBarX, MainBarY});

  MainBar.ChangePressed(2); // rectangle highlighted by default
  std::unique_ptr<Stroke> activeStroke;
  Vector2 pivot{};
  // pivots when more than on shape is selected
  // std::vector<Vector2> allPivots;
  // this status is helping to move the slected Shape
  bool DragForMOve = false;
  bool Resizing = false;
  bool ArrowAhndlesClicked = false;
  bool HandMovement = false;
  Shape *Clicked = nullptr;
  Vector2 prev{};
  float Zoom = 1;
  Vector2 Pivot_Canvas = {0, 0};
  float MiniMap_height = 152.0f;
  float MiniMap_width = 224.0f;
  MiniMap MiniMap({(float)GetScreenWidth() - MiniMap_width - Theme::EDGE_MARGIN,
                   Theme::EDGE_MARGIN},
                  MiniMap_height, MiniMap_width);
  Logo logo(icons.Get(TOOL_PENCIL));
  UndoRedoPanel undoRedoPanel;
  ZoomIndicator zoomIndicator;
  zoomIndicator.UpdateLayout(Zoom);
  bool Rotation = false;
  bool spacePanning = false;
  std::string currentPath;
  while (!WindowShouldClose()) {
    SetExitKey(KEY_NULL);

    // this part of code checks the zoom if applied else remains in 0.52--10
    camera.offset = {GetScreenWidth() / 2.0f, GetScreenHeight() / 2.0f};
    if (IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL)) {
      float MouseWheelTicks = GetMouseWheelMove();
      Zoom *= std::pow(1.1f, MouseWheelTicks);
      Zoom = std::clamp(Zoom, MIN_ZOOM, MAX_ZOOM);
    }
    camera.zoom = Zoom;
    // moving vertically
    if (!IsKeyDown(KEY_LEFT_CONTROL) && !IsKeyDown(KEY_RIGHT_CONTROL)) {
      if (IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT)) {
        float MouseWheelTicks = GetMouseWheelMove();
        Camera_Target = {Camera_Target.x + (100 * MouseWheelTicks),
                         Camera_Target.y};
      } else if (!IsKeyDown(KEY_LEFT_SHIFT) && !IsKeyDown(KEY_RIGHT_SHIFT)) {
        float MouseWheelTicks = GetMouseWheelMove();
        Camera_Target = {Camera_Target.x,
                         Camera_Target.y + (100 * MouseWheelTicks * -1)};
      }
    }
    MiniMap.SetHeightOFMiniScreen(
        {(float)GetScreenWidth() - MiniMap_width - ToolbarConfig::TOOLBAR_LEFT,
         ToolbarConfig::TOOLBAR_LEFT});
    MiniMap.Update(canvas, camera, Camera_Target);
    undoRedoPanel.UpdateLayout();
    zoomIndicator.UpdateLayout(Zoom);

    // Keep toolbar vertically centered in visible canvas area when window is
    // resized
    float currentCanvasTop = ToolbarConfig::TOP_BAR_HEIGHT;
    float currentCanvasHeight = (float)GetScreenHeight() - currentCanvasTop;
    float targetBarY = currentCanvasTop +
                       (currentCanvasHeight - MainBar.GetDimension().y) / 2.0f;
    if (MainBar.GetOrigin().y != targetBarY ||
        MainBar.GetOrigin().x != ToolbarConfig::TOOLBAR_LEFT) {
      MainBar.SetPosition(Vector2{ToolbarConfig::TOOLBAR_LEFT, targetBarY});
    }
    // this is the mouse for the screen
    Vector2 mouse = GetMousePosition();
    // this is the mouse coords needed for the actual infiinte world
    Vector2 WorldMouse = GetScreenToWorld2D(mouse, camera);

    // this part of code is used to give name to the title box
    // ch is having one sharacter you entered in the buffer
    if (logo.IsEditing()) {

      int ch = GetCharPressed();
      bool haseditted = false;
      if (IsKeyPressed(KEY_BACKSPACE) && logo.buffer.size() > 0) {
        logo.buffer.pop_back();
        haseditted = true;
      }
      if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_ESCAPE)) {
        logo.SetBoardName(logo.buffer);
        logo.EndEditing();
      }
      while (ch > 0) {
        logo.buffer.push_back((char)ch);
        haseditted = true;
        logo.RecalculateBounds();
        ch = GetCharPressed();
      }
      if (haseditted)
        logo.RecalculateBounds();
    }

    SyncBottomPanel(bottomPanel,
                    canvas); // hidden unless 1 shape selected
                             // bottom panel click (runs once per press)
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
        bottomPanel.Contains(mouse)) {
      canvas.CommitText();
      auto hit = bottomPanel.HandleClick(mouse);

      if (hit.part == BottomPanel::Part::Border &&
          canvas.GetSizeOfselected() == 1)
        canvas.GetLatestSelected()->SetColor(bottomPanel.GetBorderColor());
      if (hit.part == BottomPanel::Part::Body &&
          canvas.GetSizeOfselected() == 1 &&
          canvas.GetLatestSelected()->CanFill())
        canvas.GetLatestSelected()->SetFill(bottomPanel.GetBodyColor());
      if (hit.part == BottomPanel::Part::Width &&
          canvas.GetSizeOfselected() == 1 &&
          canvas.GetLatestSelected()->HasStroke())
        canvas.GetLatestSelected()->SetThickness(bottomPanel.GetWidthValue());

      if (hit.part == BottomPanel::Part::Delete) {
        canvas.DeleteSelected();
        DragForMOve = false;
        Clicked = nullptr;
      }
    }

    if (!dragging &&
        !canvas.IsEditingText()) { // don't switch tools mid-drag plus ensure
                                   // typing isn't interrupted by pressing
                                   // below mentioned keys
      if (IsKeyPressed(KEY_H))
        MainBar.ChangePressed(TOOL_HAND);
      if (IsKeyPressed(KEY_V))
        MainBar.ChangePressed(TOOL_SELECT);
      if (IsKeyPressed(KEY_R))
        MainBar.ChangePressed(TOOL_RECT);
      if (IsKeyPressed(KEY_D))
        MainBar.ChangePressed(TOOL_DIAMOND);
      if (IsKeyPressed(KEY_O))
        MainBar.ChangePressed(TOOL_ELLIPSE);
      if (IsKeyPressed(KEY_A))
        MainBar.ChangePressed(TOOL_ARROW);
      if (IsKeyPressed(KEY_L))
        MainBar.ChangePressed(TOOL_LINE);
      if (IsKeyPressed(KEY_P))
        MainBar.ChangePressed(TOOL_PENCIL);
      if (IsKeyPressed(KEY_T))
        MainBar.ChangePressed(TOOL_TEXT);
      if (IsKeyPressed(KEY_K))
        MainBar.ChangePressed(TOOL_TWINKLE);
      if (IsKeyPressed(KEY_E))
        MainBar.ChangePressed(TOOL_ERASER);
      if (IsKeyPressed(KEY_H) || IsKeyPressed(KEY_V) || IsKeyPressed(KEY_R) ||
          IsKeyPressed(KEY_D) || IsKeyPressed(KEY_O) || IsKeyPressed(KEY_A) ||
          IsKeyPressed(KEY_L) || IsKeyPressed(KEY_P) || IsKeyPressed(KEY_T) ||
          IsKeyPressed(KEY_K) || IsKeyPressed(KEY_E)) {
        canvas.ClearSelected();
        DragForMOve = false;
        Resizing = false;
        ArrowAhndlesClicked = false;
        Pivot_Canvas = mouse;
        if (activeStroke)
          canvas.Add(std::move(activeStroke));
      }
    }
    // check if you pressed the CTRL either LEFT or Right
    bool isCtrlDown =
        IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
    // Checking if the SHIFT is pressed because of three functionalities
    // CTRL +S  // save once after that saving will implicityly replace the
    // older and not open DB CTRL + SHIFT + S  opens the dialog box every time
    // CTRL + O is used to render a file
    bool isShiftDown = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);

    if (isCtrlDown && IsKeyPressed(KEY_S)) {
      // open the dialog box 1 - first time 2- when shift is pressed
      if (isShiftDown || currentPath.empty()) { // Save As, or first save
        // what this does is that opens the saving Dialog box and returns the
        // name you saved this name is saved locally so that in the same time if
        // you pressed ctrl s again the dialog box will not open but the
        // previous file will updated
        std::string p = SelectFileToSave("board.json");
        // save board fucntion runs every case if you do successfull save
        // causing the JsonFromShape to run then make a Json file
        if (!p.empty() && SaveBoard(canvas, logo.GetBoardName(), p.c_str()))
          currentPath = p; // only remember it if saving worked
      } else {
        SaveBoard(canvas, logo.GetBoardName(), currentPath.c_str());
      }
    }

    if (isCtrlDown && IsKeyPressed(KEY_O)) {
      std::string p = SelectFileToOpen();
      if (!p.empty() &&
          // load board does the opposite thing fetch the json then run
          // shapeFromJson to make new shape vector
          LoadBoardFromFile(canvas, logo.GetBoardName(), p.c_str())) {
        currentPath = p;
        logo.RecalculateBounds();
      }
    }
    bool inBar = (mouse.x >= MainBar.GetOrigin().x &&
                  mouse.x <= MainBar.GetOrigin().x + MainBar.GetDimension().x &&
                  mouse.y >= MainBar.GetOrigin().y &&
                  mouse.y <= MainBar.GetOrigin().y + MainBar.GetDimension().y);
    // checks three things
    // if the click is under the bar it means youve tried to change the tool
    // you are trying to draw a thing so set the origin
    // you are using the pencil .. so make the empty stroke object
    bool spaceHeld = !canvas.IsEditingText() && IsKeyDown(KEY_SPACE);

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
      Rectangle barRect = {MainBar.GetOrigin().x, MainBar.GetOrigin().y,
                           MainBar.GetDimension().x, MainBar.GetDimension().y};

      logo.HitAtText(mouse);
      // the element which is clicked just now is it already selected or not ?
      // remeber the distinction
      // if there is a click on the bar its the status change
      // when not then it means the things getting drawn
      if (IsPointOverUI(mouse, MainBar, MiniMap, logo, zoomIndicator,
                        undoRedoPanel, bottomPanel)) {
        canvas.CommitText(); // finish any text being edited when clicking on UI
        DragForMOve = false;
        Clicked = nullptr;
        Resizing = false;
        Rotation = false;
        ArrowAhndlesClicked = false;

        if (CheckCollisionPointRec(mouse, barRect)) {
          MainBar.SelectAbutton(mouse); // click changes pressed
          canvas.ClearSelected();
        } else if (zoomIndicator.Contains(mouse)) {
          if (zoomIndicator.HandleClick(mouse, Zoom, MIN_ZOOM, MAX_ZOOM)) {
            camera.zoom = Zoom;
            zoomIndicator.UpdateLayout(Zoom);
          }
        }
      } else if (MainBar.GetPressed() == TOOL_HAND &&
                 !CheckCollisionPointRec(mouse, barRect)) {
        Pivot_Canvas = mouse;
        HandMovement = true;
      } else if (spaceHeld) {
        spacePanning = true;
        Pivot_Canvas = mouse;

      } else {

        if (MainBar.GetPressed() == TOOL_SELECT &&
            IsMouseButtonPressed(MOUSE_LEFT_BUTTON) &&
            canvas.GetSizeOfselected() >= 1) {
          Arrow *res = dynamic_cast<Arrow *>(canvas.GetLatestSelected());
          if (res && res->IsClickOnArrowHandles(WorldMouse, Zoom)) {
            ArrowAhndlesClicked = true;
          } else
            ArrowAhndlesClicked = false;
          std::cout << " ArrowAhndlesClicked " << ArrowAhndlesClicked
                    << std::endl;
        }

        if (MainBar.GetPressed() == TOOL_TEXT)
          canvas.TextClick(WorldMouse);

        if (MainBar.GetPressed() == TOOL_ERASER)
          eraser.Begin(canvas, WorldMouse, Zoom);

        // this is a case for pencil stroke
        if (MainBar.GetPressed() == TOOL_PENCIL) {
          activeStroke = std::make_unique<Stroke>();
          activeStroke->AddPoint(WorldMouse);
        }

        // this piece of code decides which element will be drawn
        if (ToolToShape(MainBar.GetPressed(), current)) {
          origin = WorldMouse; // only start a drag for shape tools
          dragging = true;
        }
        // for selecting any shape
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) &&
            MainBar.GetPressed() == TOOL_SELECT) {
          bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
          canvas.SetSelected(WorldMouse, shift, 6.0 / Zoom);
          if (canvas.GetSizeOfselected() == 0) {

            Clicked = nullptr;
            DragForMOve = false;
          }
        }
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) &&
            MainBar.GetPressed() == TOOL_SELECT &&
            canvas.GetSizeOfselected() >= 1 && !ArrowAhndlesClicked) {
          if (canvas.BeginResize(WorldMouse, Zoom))
            Resizing = true;
          else
            Resizing = false;
        }
        // setting the pivot  the selected shape in order to move it
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) &&
            MainBar.GetPressed() == TOOL_SELECT && !Resizing &&
            !ArrowAhndlesClicked) {
          Clicked = canvas.BodyClickedCheck(WorldMouse);
          if (!Clicked && canvas.GetSizeOfselected() == 0) {
            pivot = {0, 0};
            prev = {0, 0};
            DragForMOve = false;
            Clicked = nullptr;
          } else if (Clicked && canvas.GetSizeOfselected() == 1) {
            pivot = {WorldMouse.x - Clicked->GetBounds().x,
                     WorldMouse.y - Clicked->GetBounds().y};
            DragForMOve = true;
          } else if (canvas.GetSizeOfselected() > 1) {
            Rectangle temp = canvas.GetWholeARect();
            pivot = {WorldMouse.x - temp.x, WorldMouse.y - temp.y};
            DragForMOve = true;
          }
        }
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) &&
            canvas.GetSizeOfselected() >= 1 &&
            MainBar.GetPressed() == TOOL_SELECT && !Resizing &&
            !ArrowAhndlesClicked) {
          if (canvas.BeginRotation(WorldMouse, 6.0 / Zoom))
            Rotation = true;
          else
            Rotation = false;
        }
      }
    }
    // typing into the text being edited + Esc to finish it
    canvas.UpdateText();

    // For the twinkle

    bool drawing = !spacePanning && MainBar.GetPressed() == TOOL_TWINKLE &&
                   IsMouseButtonDown(MOUSE_BUTTON_LEFT);

    twinkle.Tick(drawing);

    if (drawing) {
      runForOneTime = 1;
      if (!inBar) // it stops including the point on the toolbar
      {
        twinkle.addPoint(WorldMouse, true);
      }

    } else if (MainBar.GetPressed() == TOOL_TWINKLE && twinkle.notEmpty()) {
      if (runForOneTime) {
        twinkle.lineBreaker();
        runForOneTime = 0;
      }
    }

    twinkle.Update();

    // this portion when the button is being pressed and holded
    // adding the stroke in the canvas array
    if (activeStroke && IsMouseButtonDown(MOUSE_BUTTON_LEFT))
      activeStroke->AddPoint(WorldMouse);

    // eraser: sweep while the button is held, stop on release
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) &&
        MainBar.GetPressed() == TOOL_ERASER)
      eraser.Update(canvas, WorldMouse, Zoom);
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
      eraser.End();

    // moving the slected shape through dragging
    if (IsMouseButtonDown(MOUSE_LEFT_BUTTON) &&
        MainBar.GetPressed() == TOOL_SELECT && Resizing &&
        canvas.GetSizeOfselected() >= 1) {
      std::cout << "inhere " << std::endl;
      canvas.UpdateResize(WorldMouse);
    }
    if (IsMouseButtonDown(MOUSE_LEFT_BUTTON) &&
        MainBar.GetPressed() == TOOL_SELECT && Rotation &&
        canvas.GetSizeOfselected() >= 1 && !Resizing) {
      canvas.UpdateAngle(WorldMouse);
    }
    if (MainBar.GetPressed() == TOOL_SELECT &&
        IsMouseButtonDown(MOUSE_LEFT_BUTTON) && !Resizing && !Rotation &&
        ArrowAhndlesClicked) {
      Arrow *res = canvas.SelectedArrow;
      if (res) {
        if (res->pointsStatus[0])
          res->SetStart(WorldMouse);
        else if (res->pointsStatus[1])
          res->SetMid(WorldMouse);
        else if (res->pointsStatus[2])
          res->SetEnd(WorldMouse);
      }
    }
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) && DragForMOve && !Resizing &&
        !Rotation && !ArrowAhndlesClicked) {
      // Vector2 mouse = GetMousePosition();
      if (WorldMouse.x != prev.x || WorldMouse.y != prev.y) {
        prev = WorldMouse;
        if (canvas.GetSizeOfselected() > 1) {
          canvas.MoveAllSelectedTogether(
              {WorldMouse.x - pivot.x, WorldMouse.y - pivot.y});
        } else
          Clicked->MoveElement(
              {WorldMouse.x - pivot.x, WorldMouse.y - pivot.y});
      }
    }

    if (spacePanning) {
      if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) && spaceHeld) {
        float Xpos = (mouse.x - Pivot_Canvas.x) / Zoom;
        float Ypos = (mouse.y - Pivot_Canvas.y) / Zoom;
        Camera_Target = {Camera_Target.x - Xpos, Camera_Target.y - Ypos};
        Pivot_Canvas = mouse;
      } else {
        spacePanning = false;
      }
    }

    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) &&
        MainBar.GetPressed() == TOOL_HAND && HandMovement) {
      float Xpos = (mouse.x - Pivot_Canvas.x) / Zoom;
      float Ypos = (mouse.y - Pivot_Canvas.y) / Zoom;
      Camera_Target = {Camera_Target.x - Xpos, Camera_Target.y - Ypos};
      Pivot_Canvas = mouse;
    }
    // mouse released
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && DragForMOve) {
      DragForMOve = false;
      Clicked = nullptr;
    }
    if (MainBar.GetPressed() == TOOL_SELECT &&
        canvas.GetSizeOfselected() >= 1 &&
        IsMouseButtonReleased(MOUSE_LEFT_BUTTON) && Resizing) {
      Resizing = false;
      canvas.EndResize();
    }
    if (MainBar.GetPressed() == TOOL_HAND && HandMovement &&
        IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
      HandMovement = false;
    if (MainBar.GetPressed() == TOOL_SELECT &&
        IsMouseButtonReleased(MOUSE_LEFT_BUTTON) && ArrowAhndlesClicked) {
      Arrow *res = canvas.SelectedArrow;
      if (res) {
        res->pointsStatus = {0, 0, 0};

        ArrowAhndlesClicked = false;
      }
    }
    if (MainBar.GetPressed() == TOOL_SELECT &&
        canvas.GetSizeOfselected() >= 1 &&
        IsMouseButtonReleased(MOUSE_LEFT_BUTTON) && Rotation) {
      Rotation = false;
      canvas.EndRotation();
    }
    if (MainBar.GetPressed() == TOOL_PENCIL && activeStroke &&
        IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
      if (MainBar.GetPressed() == TOOL_PENCIL)
        canvas.Add(std::move(activeStroke));
    }
    if (dragging && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
      if (MainBar.GetPressed() != TOOL_SELECT) {
        canvas.Add(MakeShape(current, origin, WorldMouse));
      }
      dragging = false;
    }
    camera.target = Camera_Target;
    // selection may have changed this frame, refresh before drawing
    SyncBottomPanel(bottomPanel, canvas);
    BeginDrawing();
    ClearBackground(windowColor);
    BeginMode2D(camera);
    DrawDotGrid(camera, Zoom);
    canvas.Draw(); // also draws the text being edited
    canvas.DrawBoundaries(Zoom);
    if (ArrowAhndlesClicked)
      canvas.SelectedArrow->DrawHandlesofArrow();

    if (twinkle.notEmpty()) {
      twinkle.Draw();
    }
    if (activeStroke)
      activeStroke->Draw();

    if (MainBar.GetPressed() == TOOL_ERASER &&
        !IsPointOverUI(mouse, MainBar, MiniMap, logo, zoomIndicator,
                       undoRedoPanel, bottomPanel))
      eraser.DrawCursor(WorldMouse, Zoom);
    if (dragging && !DragForMOve && !Resizing && !Rotation &&
        !ArrowAhndlesClicked && !logo.IsEditing()) {
      if (MainBar.GetPressed() == TOOL_SELECT) {
        Rectangle fresh = MakeShape(current, origin, WorldMouse)->GetBounds();
        canvas.CheckForEnclosingShapes(fresh);
      }
      MakeShape(current, origin, WorldMouse)->Draw(); // live preview
    }
    EndMode2D();

    MainBar.UpdateState(mouse);
    bottomPanel.UpdateHover(mouse);
    undoRedoPanel.UpdateHover(mouse);
    zoomIndicator.UpdateHover(mouse);
    if (spaceHeld || spacePanning) {
      SetMouseCursor(MOUSE_CURSOR_RESIZE_ALL);
    } else if (undoRedoPanel.IsAnyButtonHovered() ||
               zoomIndicator.IsAnyButtonHovered()) {
      SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    }
    MainBar.Draw();
    bottomPanel.Draw();
    logo.Draw();
    DrawTopHint(logo.GetBounds().x + logo.GetBounds().width,
                (float)GetScreenWidth() - MiniMap_width -
                    ToolbarConfig::TOOLBAR_LEFT);
    MiniMap.Draw(canvas);
    undoRedoPanel.Draw();
    zoomIndicator.Draw(Zoom);
    EndDrawing();
  }

  MiniMap.Unload();
  logo.Unload();
  AppFonts::Unload();
  QuitDialogs();
  CloseWindow();
}
