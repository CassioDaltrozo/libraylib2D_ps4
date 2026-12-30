#include "raylib.h"

int main(void) {
    InitWindow(960, 960, "Teste libraylib2D PS4");
    InitAudioDevice();

    Texture2D tex = LoadTexture("assets/sprite.png");
    Music bgm = LoadMusicStream("assets/bgm.wav");
    PlayMusicStream(bgm);

    Camera2D cam = { .target = { 0, 0 }, .offset = { 480, 480 }, .zoom = 1.0f };

    while (!WindowShouldClose()) {
        UpdateMusicStream(bgm);

        BeginDrawing();
        ClearBackground((Color){ 20, 20, 28, 255 });

        BeginMode2D(cam);
        DrawRectangle(0, 0, 120, 120, (Color){ 220, 70, 70, 255 });
        if (tex.tex) DrawTexture(tex, 160, 0, (Color){ 255, 255, 255, 255 });
        EndMode2D();

        DrawText(TextFormat("FPS: %d", GetFPS()), 20, 20, 16, (Color){ 255, 255, 255, 255 });
        EndDrawing();
    }

    UnloadMusicStream(bgm);
    UnloadTexture(tex);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}