#include <cmath>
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
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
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
    ClearBackground(LIGHTGRAY);

    BeginMode2D(camera);

    // TODO: Move this logic to a separate DrawCanvas() function
    // Shadow behind the canvas
    DrawRectangle(canvas.position.x + 5, canvas.position.y + 5, canvas.width,
                  canvas.height, DARKGRAY);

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

    // TODO: Change tool and color selection to use GUI + Shortcuts
    DrawRectangle(0, 0, currentScreenWidth, 40, BLUE);
    DrawText("Shortcuts: 1 - Pencil, 2 - Eraser, 3 - Line, 4 - Rectangle, 5 - "
             "Circle | "
             "R - Red, G - Green, B - Blue, K - Black | S - Save drawing",
             10, 10, 20, WHITE);

    EndDrawing();
  }

  CloseWindow();
  return 0;
}
