#include <cmath>
#include <cstddef>
#include <iostream>
#include <raylib.h>

struct Canvas {
  RenderTexture2D target;
  int width;
  int height;
  Vector2 position;
};

static Camera2D camera = {
    .offset = {0.0, 0.0}, .target = {0.0, 0.0}, .rotation = 0.0f, .zoom = 1.0f};

Canvas CreateCanvas(int width, int height) {
  Canvas c;

  c.width = width;
  c.height = height;
  c.target = LoadRenderTexture(width, height);
  c.position = {0, 0};

  BeginTextureMode(c.target);
  ClearBackground(WHITE);
  EndTextureMode();

  return c;
}

enum Tool { PENCIL, ERASER, LINE, RECTANGLE, CIRCLE };

struct PaintState {
  Tool currentTool = PENCIL;
  Color currentColor = BLACK;
  float brushSize = 5.0f;
  Vector2 startMousePos = {0, 0};
  bool isDrawing = false;
};

void SaveToPng(Canvas canvas, const char *filename) {
  Image img = LoadImageFromTexture(canvas.target.texture);
  ImageFlipVertical(&img); // RenderTexture has flipped Y axis
  ExportImage(img, filename);
  UnloadImage(img);
}

Rectangle GetNormalizedRect(Vector2 p1, Vector2 p2) {
  float x = (p1.x < p2.x) ? p1.x : p2.x;
  float y = (p1.y < p2.y) ? p1.y : p2.y;

  float width = fabsf(p2.x - p1.x);
  float height = fabsf(p2.y - p1.y);
  return {x, y, width, height};
}

// TODO:
// 	Move GUI to a separate file
//	Canvas should not be passed as a param - handle saving elsewhere
//	Instead of hardcoding GUIs positions, try passing all elements to draw
// 		to a loop which will increment pixel position accordingly
void DrawGuiPanel(Rectangle guiPanel, Vector2 mousePos, PaintState &state,
                  Canvas canvas) {
  DrawRectangleRec(guiPanel, GetColor(0x727f96FF));

  // Tools
  const char *toolNames[] = {"Pencil", "Eraser", "Line", "Rectangle", "Circle"};

  for (size_t i = 0; i < 5; ++i) {
    Rectangle btnRect = {10, (float)(20 + i * 50), 100, 40};
    bool isHovered = CheckCollisionPointRec(mousePos, btnRect);

    Color btnColor = GetColor(0x727f96FF);

    if (state.currentTool == i) {
      btnColor = GetColor(0x566071FF);
    } else if (isHovered) {
      btnColor = GetColor(0xA1AABAFF);
    }

    DrawRectangleRec(btnRect, btnColor);
    DrawRectangleLinesEx(btnRect, 1, GetColor(0x566071FF));
    DrawText(toolNames[i], btnRect.x + 8, btnRect.y + 14, 16, WHITE);

    if (isHovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
      state.currentTool = (Tool)i;

    // Colors
    // clang-format off
	Color colors[] = {
		GetColor(0x111323FF),
		GetColor(0x374566FF),
		GetColor(0x8497b3FF),
		GetColor(0x692e4bFF),
		GetColor(0xb35447FF),
		GetColor(0xcfb463FF),
		GetColor(0x50785dFF),
		GetColor(0xe8dcd8FF),
	};
    // clang-format on

    int colorCount = sizeof(colors) / sizeof(colors[0]);

    DrawText("Colors", 12, 310, 16, WHITE);

    for (int i = 0; i < colorCount; ++i) {
      int row = i / 2;
      int col = i % 2;

      Rectangle colorRect = {(float)(16 + col * 40), (float)(335 + row * 40),
                             32, 32};

      bool isHovered = CheckCollisionPointRec(mousePos, colorRect);
      DrawRectangleRec(colorRect, colors[i]);

      DrawRectangleLinesEx(colorRect, 1, GetColor(0x566071FF));

      if (isHovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        state.currentColor = colors[i];
      }
    }

    // Save
    Rectangle saveRect = {10, (float)(guiPanel.height - 60), 100, 40};
    bool saveHovered = CheckCollisionPointRec(mousePos, saveRect);
    DrawRectangleRec(saveRect,
                     saveHovered ? GetColor(0xA1AABAFF) : GetColor(0x727f96FF));

    DrawRectangleLinesEx(saveRect, 1, GetColor(0x566071FF));
    DrawText("Save", saveRect.x + 8, saveRect.y + 14, 16, WHITE);

    if (saveHovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
      std::cout << "Saving\n";
      SaveToPng(canvas, "drawing.png");
    }
  }
}

int main() {
  SetConfigFlags(FLAG_WINDOW_RESIZABLE);
  InitWindow(1280, 720, "C++ Drawing App");
  SetTargetFPS(60);

  Canvas canvas = CreateCanvas(800, 600);
  PaintState state;

  Vector2 lastMousePos = {0, 0};

  while (!WindowShouldClose()) {
    // Pan
    if (IsMouseButtonDown(MOUSE_MIDDLE_BUTTON)) {
      Vector2 delta = GetMouseDelta();
      camera.target.x -= delta.x / camera.zoom;
      camera.target.y -= delta.y / camera.zoom;
    }

    // Zoom
    float wheel = GetMouseWheelMove();
    if (wheel != 0.0f) {
      Vector2 mouseWorldPos = GetScreenToWorld2D(GetMousePosition(), camera);

      camera.offset = GetMousePosition();
      camera.target = mouseWorldPos;

      camera.zoom += wheel * 0.1f;

      if (camera.zoom < 0.1f)
        camera.zoom = 0.1f;
      if (camera.zoom > 10.0f)
        camera.zoom = 10.0f;
    }

    int currentScreenWidth = GetScreenWidth();
    int currentScreenHeight = GetScreenHeight();

    canvas.position = {(float)(currentScreenWidth - canvas.width) / 2.0f,
                       (float)(currentScreenHeight - canvas.height) / 2.0f +
                           20.0f};

    Vector2 mousePos = GetMousePosition();

    // GUI Panel
    Rectangle guiPanel = {0, 0, 120, (float)currentScreenHeight};
    bool isMouseOverGui = CheckCollisionPointRec(mousePos, guiPanel);

    Vector2 worldMousePos = GetScreenToWorld2D(mousePos, camera);
    Vector2 canvasMousePos = {worldMousePos.x - canvas.position.x,
                              worldMousePos.y - canvas.position.y};

    // Tool selection
    if (IsKeyPressed(KEY_ONE))
      state.currentTool = PENCIL;
    if (IsKeyPressed(KEY_TWO))
      state.currentTool = ERASER;
    if (IsKeyPressed(KEY_THREE))
      state.currentTool = LINE;
    if (IsKeyPressed(KEY_FOUR))
      state.currentTool = RECTANGLE;
    if (IsKeyPressed(KEY_FIVE))
      state.currentTool = CIRCLE;

    // Color selection
    if (IsKeyPressed(KEY_R))
      state.currentColor = RED;
    if (IsKeyPressed(KEY_G))
      state.currentColor = GREEN;
    if (IsKeyPressed(KEY_B))
      state.currentColor = BLUE;
    if (IsKeyPressed(KEY_K))
      state.currentColor = BLACK;

    // Save
    if (IsKeyPressed(KEY_S)) {
      std::cout << "ZAPIS\n";
      SaveToPng(canvas, "drawing.png");
    }

    // TODO: Move this logic to a separate HandleDrawing() function
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !isMouseOverGui) {
      state.isDrawing = true;
      state.startMousePos = canvasMousePos;
      lastMousePos = canvasMousePos;
    }

    if (state.isDrawing && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
      BeginTextureMode(canvas.target);
      if (state.currentTool == PENCIL) {
        DrawLineEx(lastMousePos, canvasMousePos, state.brushSize,
                   state.currentColor);

        // Edge smoothing
        DrawCircleV(canvasMousePos, state.brushSize / 2.0f, state.currentColor);
      } else if (state.currentTool == ERASER) {
        DrawLineEx(lastMousePos, canvasMousePos, state.brushSize * 2, WHITE);
        DrawCircleV(canvasMousePos, state.brushSize, WHITE);
      }
      EndTextureMode();
      lastMousePos = canvasMousePos;
    }

    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && state.isDrawing) {
      state.isDrawing = false;

      BeginTextureMode(canvas.target);

      if (state.currentTool == LINE) {
        DrawLineEx(state.startMousePos, canvasMousePos, state.brushSize,
                   state.currentColor);
      } else if (state.currentTool == RECTANGLE) {
        Rectangle rect = GetNormalizedRect(state.startMousePos, canvasMousePos);
        DrawRectangleLinesEx(rect, state.brushSize, state.currentColor);
      } else if (state.currentTool == CIRCLE) {
        float dx = canvasMousePos.x - state.startMousePos.x;
        float dy = canvasMousePos.y - state.startMousePos.y;

        float radius = sqrt(dx * dx + dy * dy);

        DrawRing({state.startMousePos.x, state.startMousePos.y}, radius,
                 radius + state.brushSize, 0, 360, 0, state.currentColor);
      }
      EndTextureMode();
    }

    BeginDrawing();
    ClearBackground(GetColor(0x566071FF));

    BeginMode2D(camera);

    // TODO: Move this logic to a separate DrawCanvas() function
    // Shadow behind the canvas
    DrawRectangle(canvas.position.x + 5, canvas.position.y + 5, canvas.width,
                  canvas.height, GetColor(0x3F4651FF));

    // Canvas
    DrawTextureRec(canvas.target.texture,
                   {0, 0, (float)canvas.target.texture.width,
                    (float)-canvas.target.texture.height},
                   canvas.position, WHITE);

    // TODO: Move this logic to a separate ShapePreview() function
    // Shape preview before LMB is released
    if (state.isDrawing &&
        (state.currentTool == LINE || state.currentTool == RECTANGLE ||
         state.currentTool == CIRCLE)) {
      Vector2 screenStart = {state.startMousePos.x + canvas.position.x,
                             state.startMousePos.y + canvas.position.y};
      if (state.currentTool == LINE)
        DrawLineEx(screenStart, worldMousePos, state.brushSize,
                   state.currentColor);
      if (state.currentTool == RECTANGLE) {
        Rectangle rect = GetNormalizedRect(screenStart, worldMousePos);
        DrawRectangleLinesEx(rect, state.brushSize, state.currentColor);
      }
      if (state.currentTool == CIRCLE) {
        float radius = sqrt((worldMousePos.x - screenStart.x) *
                                (worldMousePos.x - screenStart.x) +
                            (worldMousePos.y - screenStart.y) *
                                (worldMousePos.y - screenStart.y));

        DrawRing({screenStart.x, screenStart.y}, radius,
                 radius + state.brushSize, 0, 360, 0, state.currentColor);
      }
    }

    EndMode2D();

    // TODO: Change shortcut keys
    DrawGuiPanel(guiPanel, mousePos, state, canvas);

    EndDrawing();
  }

  CloseWindow();
  return 0;
}
