#ifndef RAYLIB_PS4_H
#define RAYLIB_PS4_H

#include <SDL2/SDL.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

// --- TIPOS BÁSICOS ---
typedef struct Vector2 { float x; float y; } Vector2;
typedef struct Rectangle { float x; float y; float width; float height; } Rectangle;
typedef struct Color { unsigned char r; unsigned char g; unsigned char b; unsigned char a; } Color;

typedef struct Texture2D {
    SDL_Texture *tex;
    int width;
    int height;
} Texture2D;

typedef struct Camera2D {
    Vector2 offset;
    Vector2 target;
    float rotation;
    float zoom;
} Camera2D;

typedef struct Sound { Uint8 *buf; Uint32 len; } Sound;
typedef struct Music { Uint8 *buf; Uint32 len; Uint32 pos; bool playing; } Music;

// --- CORES PADRÃO DA RAYLIB ---
#define RAYWHITE   (Color){ 245, 245, 245, 255 }
#define WHITE      (Color){ 255, 255, 255, 255 }
#define BLACK      (Color){ 0, 0, 0, 255 }
#define RED        (Color){ 230, 41, 55, 255 }
#define MAROON     (Color){ 190, 33, 55, 255 }
#define GREEN      (Color){ 0, 228, 48, 255 }
#define LIME       (Color){ 0, 158, 47, 255 }
#define DARKGREEN  (Color){ 0, 117, 44, 255 }
#define BLUE       (Color){ 0, 121, 241, 255 }
#define SKYBLUE    (Color){ 102, 191, 255, 255 }
#define DARKBLUE   (Color){ 0, 82, 172, 255 }
#define YELLOW     (Color){ 253, 249, 0, 255 }
#define GOLD       (Color){ 255, 203, 0, 255 }
#define ORANGE     (Color){ 255, 161, 0, 255 }
#define PURPLE     (Color){ 200, 122, 255, 255 }
#define VIOLET     (Color){ 135, 60, 190, 255 }
#define GRAY       (Color){ 130, 130, 130, 255 }
#define LIGHTGRAY  (Color){ 200, 200, 200, 255 }
#define DARKGRAY   (Color){ 80, 80, 80, 255 }
#define BROWN      (Color){ 127, 106, 79, 255 }
#define DARKBROWN  (Color){ 76, 63, 47, 255 }
#define BLANK      (Color){ 0, 0, 0, 0 }

// --- TECLAS (MAPEADAS AUTOMATICAMENTE PARA O DUALSHOCK 4) ---
enum {
    KEY_NULL = 0,
    KEY_SPACE, KEY_ENTER, KEY_ESCAPE, KEY_TAB, KEY_BACKSPACE,
    KEY_RIGHT, KEY_LEFT, KEY_DOWN, KEY_UP,
    KEY_A, KEY_B, KEY_C, KEY_D, KEY_E, KEY_F, KEY_G, KEY_H, KEY_I,
    KEY_J, KEY_K, KEY_L, KEY_M, KEY_N, KEY_O, KEY_P, KEY_Q, KEY_R,
    KEY_S, KEY_T, KEY_U, KEY_V, KEY_W, KEY_X, KEY_Y, KEY_Z,
    KEY_LEFT_SHIFT, KEY_LEFT_CONTROL,
    KEY_COUNT
};

// --- BOTÕES GAMEPAD PADRÃO RAYLIB ---
enum {
    GAMEPAD_BUTTON_UNKNOWN = 0,
    GAMEPAD_BUTTON_LEFT_FACE_UP,
    GAMEPAD_BUTTON_LEFT_FACE_RIGHT,
    GAMEPAD_BUTTON_LEFT_FACE_DOWN,
    GAMEPAD_BUTTON_LEFT_FACE_LEFT,
    GAMEPAD_BUTTON_RIGHT_FACE_UP,    // Triângulo
    GAMEPAD_BUTTON_RIGHT_FACE_RIGHT, // Círculo
    GAMEPAD_BUTTON_RIGHT_FACE_DOWN,  // X
    GAMEPAD_BUTTON_RIGHT_FACE_LEFT,  // Quadrado
    GAMEPAD_BUTTON_LEFT_TRIGGER_1,   // L1
    GAMEPAD_BUTTON_LEFT_TRIGGER_2,   // L2
    GAMEPAD_BUTTON_RIGHT_TRIGGER_1,  // R1
    GAMEPAD_BUTTON_RIGHT_TRIGGER_2,  // R2
    GAMEPAD_BUTTON_MIDDLE_LEFT,      // Share
    GAMEPAD_BUTTON_MIDDLE,           // PS
    GAMEPAD_BUTTON_MIDDLE_RIGHT,     // Options
    GAMEPAD_BUTTON_COUNT
};

// --- JANELA, TEMPO E CÂMERA ---
void InitWindow(int width, int height, const char *title);
void CloseWindow(void);
bool WindowShouldClose(void);
void SetTargetFPS(int fps);
float GetFrameTime(void);
double GetTime(void);
int GetFPS(void);
int GetScreenWidth(void);
int GetScreenHeight(void);

void BeginDrawing(void);
void EndDrawing(void);
void ClearBackground(Color color);
void BeginMode2D(Camera2D camera);
void EndMode2D(void);

// --- CORES E FORMAS 2D ---
Color Fade(Color color, float alpha);
void DrawPixel(int posX, int posY, Color color);
void DrawLine(int startPosX, int startPosY, int endPosX, int endPosY, Color color);
void DrawRectangle(int posX, int posY, int width, int height, Color color);
void DrawRectangleV(Vector2 position, Vector2 size, Color color);
void DrawRectangleRec(Rectangle rec, Color color);
void DrawRectangleLines(int posX, int posY, int width, int height, Color color);
void DrawRectangleLinesEx(Rectangle rec, float lineThick, Color color);
void DrawCircle(int centerX, int centerY, float radius, Color color);
void DrawCircleV(Vector2 center, float radius, Color color);
void DrawCircleLines(int centerX, int centerY, float radius, Color color);
void DrawEllipse(int centerX, int centerY, float radiusH, float radiusV, Color color);

// --- TEXTURAS ---
Texture2D LoadTexture(const char *fileName);
void UnloadTexture(Texture2D texture);
void DrawTexture(Texture2D texture, int posX, int posY, Color tint);
void DrawTextureV(Texture2D texture, Vector2 position, Color tint);
void DrawTextureRec(Texture2D texture, Rectangle source, Vector2 position, Color tint);
void DrawTexturePro(Texture2D texture, Rectangle source, Rectangle dest, Vector2 origin, float rotation, Color tint);

// --- TEXTO ---
void DrawText(const char *text, int posX, int posY, int fontSize, Color color);
int MeasureText(const char *text, int fontSize);
const char *TextFormat(const char *text, ...);

// --- INPUT (TECLADO VIRTUAL + GAMEPAD DUALSHOCK 4) ---
bool IsKeyPressed(int key);
bool IsKeyDown(int key);
bool IsKeyReleased(int key);
int GetCharPressed(void);

bool IsGamepadAvailable(int gamepad);
bool IsGamepadButtonPressed(int gamepad, int button);
bool IsGamepadButtonDown(int gamepad, int button);
bool IsGamepadButtonReleased(int gamepad, int button);
float GetGamepadAxisMovement(int gamepad, int axis);

// --- COLISÕES E MATEMÁTICA ---
bool CheckCollisionRecs(Rectangle rec1, Rectangle rec2);
bool CheckCollisionCircles(Vector2 center1, float radius1, Vector2 center2, float radius2);
bool CheckCollisionCircleRec(Vector2 center, float radius, Rectangle rec);
bool CheckCollisionPointRec(Vector2 point, Rectangle rec);
int GetRandomValue(int min, int max);

// --- ÁUDIO NATIVO ---
void InitAudioDevice(void);
void CloseAudioDevice(void);
Sound LoadSound(const char *fileName);
void UnloadSound(Sound sound);
void PlaySound(Sound sound);
void StopSound(Sound sound);
Music LoadMusicStream(const char *fileName);
void UnloadMusicStream(Music music);
void PlayMusicStream(Music music);
void StopMusicStream(Music music);
void UpdateMusicStream(Music music);
bool IsMusicStreamPlaying(Music music);

// --- EXTRAS DE PERFORMANCE PS4 (CACHE DE CENÁRIO) ---
void BeginMapCache(int width, int height);
void EndMapCache(void);
bool DrawMapCache(void);
void ResetMapCache(void);


//MORE EXTRAS
typedef struct Image {
    unsigned char *data;
    int width;
    int height;
    int mipmaps;
    int format;
} Image;

Image LoadImage(const char *fileName);
void ImageResize(Image *image, int newWidth, int newHeight);
void UnloadImage(Image image);
Texture2D LoadTextureFromImage(Image image);
void SetMusicVolume(Music music, float volume);

void DrawTextureEx(Texture2D texture, Vector2 position, float rotation, float scale, Color tint);
Vector2 GetMousePosition(void);

// --- MOUSE VIRTUAL (ANALÓGICO DIREITO + R2/L2) ---
enum { MOUSE_BUTTON_LEFT, MOUSE_BUTTON_RIGHT, MOUSE_BUTTON_MIDDLE };
enum { MOUSE_CURSOR_DEFAULT = 0, MOUSE_CURSOR_ARROW = 1, MOUSE_CURSOR_IBEAM = 2,
       MOUSE_CURSOR_CROSSHAIR = 3, MOUSE_CURSOR_POINTING_HAND = 4,
       MOUSE_CURSOR_NOT_ALLOWED = 10 };

int GetMouseX(void);
int GetMouseY(void);
Vector2 GetMouseDelta(void);
void SetMousePosition(int x, int y);
bool IsMouseButtonDown(int button);
bool IsMouseButtonUp(int button);
bool IsMouseButtonPressed(int button);
bool IsMouseButtonReleased(int button);
float GetMouseWheelMove(void);
void SetMouseCursor(int cursor);
void ShowCursor(void);
void HideCursor(void);
bool IsCursorHidden(void);

#endif