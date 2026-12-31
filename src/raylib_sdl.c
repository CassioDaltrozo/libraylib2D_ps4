#include "raylib.h"
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define STB_IMAGE_IMPLEMENTATION
#include <stb/stb_image.h>

unsigned int sceLibcHeapExtendedAlloc = 1;
size_t sceLibcHeapSize = 256 * 1024 * 1024;

static SDL_Window *g_window = NULL;
static SDL_Renderer *g_renderer = NULL;
static SDL_Joystick *g_pads[4] = {0};
static bool g_should_close = false;
static Uint64 g_start_time = 0, g_last_time = 0;
static float g_delta_time = 0.016f;
static int g_scr_w = 960, g_scr_h = 960;

static bool g_curr_keys[KEY_COUNT] = {0}, g_prev_keys[KEY_COUNT] = {0};
static bool g_curr_gp[4][GAMEPAD_BUTTON_COUNT] = {0}, g_prev_gp[4][GAMEPAD_BUTTON_COUNT] = {0};

// Mouse virtual (analogico direito + R2/L2)
#define CURSOR_SPEED 900.0f  // pixels por segundo
static Vector2 g_mouse = {0}, g_mouse_prev = {0};
static bool g_curr_mouse[3] = {0}, g_prev_mouse[3] = {0};
static bool g_cursor_visible = false;
static int g_cursor_shape = 0;

static bool g_cam_active = false;
static Camera2D g_cam = {0};

static const char *ps4_path(const char *path, char *buf, size_t size) {
    if (!path || path[0] == '/') return path;
    snprintf(buf, size, "/app0/%s", path);
    return buf;
}

static inline float cam_x(float x) {
    return g_cam_active ? ((x - g_cam.target.x) * g_cam.zoom + g_cam.offset.x) : x;
}

static inline float cam_y(float y) {
    return g_cam_active ? ((y - g_cam.target.y) * g_cam.zoom + g_cam.offset.y) : y;
}

static inline float cam_s(float v) {
    return g_cam_active ? (v * g_cam.zoom) : v;
}

void InitWindow(int width, int height, const char *title) {
    srand((unsigned int)time(NULL));
    g_scr_w = width;
    g_scr_h = height;
    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK);
    g_window = SDL_CreateWindow(title, SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, width, height, SDL_WINDOW_SHOWN);
    g_renderer = SDL_CreateRenderer(g_window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!g_renderer) g_renderer = SDL_CreateRenderer(g_window, -1, SDL_RENDERER_SOFTWARE);
    SDL_SetRenderDrawBlendMode(g_renderer, SDL_BLENDMODE_BLEND);
    for (int i = 0; i < SDL_NumJoysticks() && i < 4; i++) {
        g_pads[i] = SDL_JoystickOpen(i);
    }
    g_mouse = g_mouse_prev = (Vector2){ width / 2.0f, height / 2.0f };
    g_start_time = g_last_time = SDL_GetPerformanceCounter();
}

void CloseWindow(void) {
    for (int i = 0; i < 4; i++) {
        if (g_pads[i]) {
            SDL_JoystickClose(g_pads[i]);
            g_pads[i] = NULL;
        }
    }
    if (g_renderer) SDL_DestroyRenderer(g_renderer);
    if (g_window) SDL_DestroyWindow(g_window);
    SDL_Quit();
}

void SetTargetFPS(int fps) { (void)fps; }
float GetFrameTime(void) { return g_delta_time; }
double GetTime(void) { return (double)(SDL_GetPerformanceCounter() - g_start_time) / (double)SDL_GetPerformanceFrequency(); }
int GetFPS(void) { return (g_delta_time > 0.0f) ? (int)(1.0f / g_delta_time) : 60; }
int GetScreenWidth(void) { return g_scr_w; }
int GetScreenHeight(void) { return g_scr_h; }

void BeginMode2D(Camera2D camera) {
    g_cam = camera;
    if (g_cam.zoom <= 0.0f) g_cam.zoom = 1.0f;
    g_cam_active = true;
}

void EndMode2D(void) {
    g_cam_active = false;
}

static float stick_value(int axis) {
    if (!g_pads[0]) return 0.0f;
    float v = SDL_JoystickGetAxis(g_pads[0], axis) / 32767.0f;
    float m = fabsf(v);
    if (m < 0.18f) return 0.0f;            // zona morta
    m = (m - 0.18f) / 0.82f;
    if (m > 1.0f) m = 1.0f;
    return copysignf(m * m, v);            // curva: mais precisao perto do centro
}

static void update_mouse(void) {
    g_mouse_prev = g_mouse;
    memcpy(g_prev_mouse, g_curr_mouse, sizeof(g_curr_mouse));

    float dx = stick_value(2), dy = stick_value(3); // analogico direito
    if (dx != 0.0f || dy != 0.0f) g_cursor_visible = true;
    g_mouse.x = fminf(fmaxf(g_mouse.x + dx * CURSOR_SPEED * g_delta_time, 0.0f), (float)(g_scr_w - 1));
    g_mouse.y = fminf(fmaxf(g_mouse.y + dy * CURSOR_SPEED * g_delta_time, 0.0f), (float)(g_scr_h - 1));

    g_curr_mouse[0] = g_curr_gp[0][GAMEPAD_BUTTON_RIGHT_TRIGGER_2]; // esquerdo
    g_curr_mouse[1] = g_curr_gp[0][GAMEPAD_BUTTON_LEFT_TRIGGER_2];  // direito
}

static void draw_cursor(void) {
    if (!g_cursor_visible) return;
    int x = (int)g_mouse.x, y = (int)g_mouse.y;
    SDL_Rect dot = { x - 3, y - 3, 7, 7 };
    switch (g_cursor_shape) {
        case 2: // I-beam
            SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, 255);
            SDL_RenderDrawLine(g_renderer, x, y - 9, x, y + 9);
            SDL_RenderDrawLine(g_renderer, x - 4, y - 9, x + 4, y - 9);
            SDL_RenderDrawLine(g_renderer, x - 4, y + 9, x + 4, y + 9);
            break;
        case 3: // mira
            SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, 255);
            SDL_RenderDrawLine(g_renderer, x - 10, y, x + 10, y);
            SDL_RenderDrawLine(g_renderer, x, y - 10, x, y + 10);
            break;
        case 4: // apontando (clicavel)
            SDL_SetRenderDrawColor(g_renderer, 255, 161, 0, 255);
            SDL_RenderFillRect(g_renderer, &dot);
            break;
        case 10: // nao permitido
            SDL_SetRenderDrawColor(g_renderer, 230, 41, 55, 255);
            SDL_RenderDrawLine(g_renderer, x - 8, y - 8, x + 8, y + 8);
            SDL_RenderDrawLine(g_renderer, x - 8, y + 8, x + 8, y - 8);
            break;
        default: // seta branca com contorno preto
            SDL_SetRenderDrawColor(g_renderer, 255, 255, 255, 255);
            for (int i = 0; i < 16; i++)
                SDL_RenderDrawLine(g_renderer, x, y + i, x + i * 2 / 3, y + i);
            SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, 255);
            SDL_RenderDrawLine(g_renderer, x, y, x, y + 16);
            SDL_RenderDrawLine(g_renderer, x, y, x + 11, y + 16);
            SDL_RenderDrawLine(g_renderer, x, y + 16, x + 11, y + 16);
            break;
    }
}

static void update_inputs(void) {
    memcpy(g_prev_keys, g_curr_keys, sizeof(g_curr_keys));
    memset(g_curr_keys, 0, sizeof(g_curr_keys));
    memcpy(g_prev_gp, g_curr_gp, sizeof(g_curr_gp));
    memset(g_curr_gp, 0, sizeof(g_curr_gp));

    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) {
            g_should_close = true;
        } else if (e.type == SDL_JOYDEVICEADDED && e.jdevice.which < 4 && !g_pads[e.jdevice.which]) {
            g_pads[e.jdevice.which] = SDL_JoystickOpen(e.jdevice.which);
        }
    }

    SDL_JoystickUpdate();

    for (int p = 0; p < 4; p++) {
        if (!g_pads[p] && p < SDL_NumJoysticks()) g_pads[p] = SDL_JoystickOpen(p);
        if (!g_pads[p]) continue;
        Uint8 hat = SDL_JoystickGetHat(g_pads[p], 0);
        g_curr_gp[p][GAMEPAD_BUTTON_LEFT_FACE_UP]    = (hat & SDL_HAT_UP) != 0;
        g_curr_gp[p][GAMEPAD_BUTTON_LEFT_FACE_DOWN]  = (hat & SDL_HAT_DOWN) != 0;
        g_curr_gp[p][GAMEPAD_BUTTON_LEFT_FACE_LEFT]  = (hat & SDL_HAT_LEFT) != 0;
        g_curr_gp[p][GAMEPAD_BUTTON_LEFT_FACE_RIGHT] = (hat & SDL_HAT_RIGHT) != 0;
        g_curr_gp[p][GAMEPAD_BUTTON_RIGHT_FACE_DOWN]  = SDL_JoystickGetButton(g_pads[p], 0) != 0; // X
        g_curr_gp[p][GAMEPAD_BUTTON_RIGHT_FACE_RIGHT] = SDL_JoystickGetButton(g_pads[p], 1) != 0; // Circulo
        g_curr_gp[p][GAMEPAD_BUTTON_RIGHT_FACE_LEFT]  = SDL_JoystickGetButton(g_pads[p], 2) != 0; // Quadrado
        g_curr_gp[p][GAMEPAD_BUTTON_RIGHT_FACE_UP]    = SDL_JoystickGetButton(g_pads[p], 3) != 0; // Triangulo
        g_curr_gp[p][GAMEPAD_BUTTON_LEFT_TRIGGER_1]   = SDL_JoystickGetButton(g_pads[p], 4) != 0; // L1
        g_curr_gp[p][GAMEPAD_BUTTON_RIGHT_TRIGGER_1]  = SDL_JoystickGetButton(g_pads[p], 5) != 0; // R1
        g_curr_gp[p][GAMEPAD_BUTTON_LEFT_TRIGGER_2]   = SDL_JoystickGetButton(g_pads[p], 6) != 0; // L2
        g_curr_gp[p][GAMEPAD_BUTTON_RIGHT_TRIGGER_2]  = SDL_JoystickGetButton(g_pads[p], 7) != 0; // R2
        g_curr_gp[p][GAMEPAD_BUTTON_MIDDLE_LEFT]      = SDL_JoystickGetButton(g_pads[p], 8) != 0; // Share
        g_curr_gp[p][GAMEPAD_BUTTON_MIDDLE_RIGHT]     = SDL_JoystickGetButton(g_pads[p], 9) != 0; // Options
    }

    update_mouse();

    // Mapeia Controle 0 -> Teclado virtual padrao
    g_curr_keys[KEY_LEFT]  = g_curr_keys[KEY_A] = g_curr_gp[0][GAMEPAD_BUTTON_LEFT_FACE_LEFT];
    g_curr_keys[KEY_RIGHT] = g_curr_keys[KEY_D] = g_curr_gp[0][GAMEPAD_BUTTON_LEFT_FACE_RIGHT];
    g_curr_keys[KEY_UP]    = g_curr_keys[KEY_W] = g_curr_gp[0][GAMEPAD_BUTTON_LEFT_FACE_UP]   || g_curr_gp[0][GAMEPAD_BUTTON_RIGHT_TRIGGER_1];
    g_curr_keys[KEY_DOWN]  = g_curr_keys[KEY_S] = g_curr_gp[0][GAMEPAD_BUTTON_LEFT_FACE_DOWN] || g_curr_gp[0][GAMEPAD_BUTTON_LEFT_TRIGGER_1];
    g_curr_keys[KEY_SPACE] = g_curr_keys[KEY_Z] = g_curr_gp[0][GAMEPAD_BUTTON_RIGHT_FACE_DOWN];
    g_curr_keys[KEY_J]     = g_curr_keys[KEY_X] = g_curr_gp[0][GAMEPAD_BUTTON_RIGHT_FACE_LEFT];
    g_curr_keys[KEY_ENTER] = g_curr_gp[0][GAMEPAD_BUTTON_RIGHT_FACE_DOWN] || g_curr_gp[0][GAMEPAD_BUTTON_MIDDLE_RIGHT];
    g_curr_keys[KEY_TAB]   = g_curr_gp[0][GAMEPAD_BUTTON_MIDDLE_RIGHT];
    g_curr_keys[KEY_R]     = g_curr_gp[0][GAMEPAD_BUTTON_RIGHT_FACE_UP];
    g_curr_keys[KEY_Q]     = g_curr_keys[KEY_BACKSPACE] = g_curr_keys[KEY_ESCAPE] = g_curr_gp[0][GAMEPAD_BUTTON_RIGHT_FACE_RIGHT];
}

bool WindowShouldClose(void) {
    Uint64 now = SDL_GetPerformanceCounter();
    g_delta_time = (float)(now - g_last_time) / (float)SDL_GetPerformanceFrequency();
    if (g_delta_time > 0.05f) g_delta_time = 0.05f;
    g_last_time = now;
    update_inputs();
    return g_should_close;
}

bool IsKeyDown(int k)     { return (k > KEY_NULL && k < KEY_COUNT) ? g_curr_keys[k] : false; }
bool IsKeyPressed(int k)  { return (k > KEY_NULL && k < KEY_COUNT) ? (g_curr_keys[k] && !g_prev_keys[k]) : false; }
bool IsKeyReleased(int k) { return (k > KEY_NULL && k < KEY_COUNT) ? (!g_curr_keys[k] && g_prev_keys[k]) : false; }
int GetCharPressed(void)  { return 0; }

bool IsGamepadAvailable(int gp) { return (gp >= 0 && gp < 4 && g_pads[gp] != NULL); }
bool IsGamepadButtonDown(int gp, int b)     { return (gp >= 0 && gp < 4 && b > 0 && b < GAMEPAD_BUTTON_COUNT) ? g_curr_gp[gp][b] : false; }
bool IsGamepadButtonPressed(int gp, int b)  { return (gp >= 0 && gp < 4 && b > 0 && b < GAMEPAD_BUTTON_COUNT) ? (g_curr_gp[gp][b] && !g_prev_gp[gp][b]) : false; }
bool IsGamepadButtonReleased(int gp, int b) { return (gp >= 0 && gp < 4 && b > 0 && b < GAMEPAD_BUTTON_COUNT) ? (!g_curr_gp[gp][b] && g_prev_gp[gp][b]) : false; }

float GetGamepadAxisMovement(int gp, int axis) {
    if (gp < 0 || gp >= 4 || !g_pads[gp]) return 0.0f;
    Sint16 v = SDL_JoystickGetAxis(g_pads[gp], axis);
    return (abs(v) < 6000) ? 0.0f : (float)v / 32767.0f;
}

void BeginDrawing(void) {}
void EndDrawing(void) {
    draw_cursor();
    SDL_RenderPresent(g_renderer);
}

void ClearBackground(Color c) {
    SDL_SetRenderDrawColor(g_renderer, c.r, c.g, c.b, c.a);
    SDL_RenderClear(g_renderer);
}

Color Fade(Color c, float a) {
    c.a = (unsigned char)(c.a * (a < 0.0f ? 0.0f : (a > 1.0f ? 1.0f : a)));
    return c;
}

void DrawPixel(int x, int y, Color c) {
    SDL_SetRenderDrawColor(g_renderer, c.r, c.g, c.b, c.a);
    SDL_RenderDrawPoint(g_renderer, (int)cam_x((float)x), (int)cam_y((float)y));
}

void DrawLine(int x1, int y1, int x2, int y2, Color c) {
    SDL_SetRenderDrawColor(g_renderer, c.r, c.g, c.b, c.a);
    SDL_RenderDrawLine(g_renderer, (int)cam_x((float)x1), (int)cam_y((float)y1), (int)cam_x((float)x2), (int)cam_y((float)y2));
}

void DrawRectangle(int x, int y, int w, int h, Color c) {
    SDL_Rect r = { (int)cam_x((float)x), (int)cam_y((float)y), (int)cam_s((float)w), (int)cam_s((float)h) };
    SDL_SetRenderDrawColor(g_renderer, c.r, c.g, c.b, c.a);
    SDL_RenderFillRect(g_renderer, &r);
}

void DrawRectangleV(Vector2 p, Vector2 s, Color c) {
    DrawRectangle((int)p.x, (int)p.y, (int)s.x, (int)s.y, c);
}

void DrawRectangleRec(Rectangle r, Color c) {
    DrawRectangle((int)r.x, (int)r.y, (int)r.width, (int)r.height, c);
}

void DrawRectangleLines(int x, int y, int w, int h, Color c) {
    SDL_Rect r = { (int)cam_x((float)x), (int)cam_y((float)y), (int)cam_s((float)w), (int)cam_s((float)h) };
    SDL_SetRenderDrawColor(g_renderer, c.r, c.g, c.b, c.a);
    SDL_RenderDrawRect(g_renderer, &r);
}

void DrawRectangleLinesEx(Rectangle rec, float t, Color c) {
    for (int i = 0; i < (int)t; i++) {
        DrawRectangleLines((int)rec.x + i, (int)rec.y + i, (int)rec.width - i * 2, (int)rec.height - i * 2, c);
    }
}

void DrawCircle(int cx, int cy, float radius, Color c) {
    SDL_SetRenderDrawColor(g_renderer, c.r, c.g, c.b, c.a);
    int scx = (int)cam_x((float)cx), scy = (int)cam_y((float)cy), r = (int)cam_s(radius);
    if (r <= 0) return;
    for (int y = -r; y <= r; y++) {
        int dx = (int)sqrtf((float)(r * r - y * y));
        SDL_RenderDrawLine(g_renderer, scx - dx, scy + y, scx + dx, scy + y);
    }
}

void DrawCircleV(Vector2 center, float radius, Color c) {
    DrawCircle((int)center.x, (int)center.y, radius, c);
}

void DrawCircleLines(int cx, int cy, float radius, Color c) {
    SDL_SetRenderDrawColor(g_renderer, c.r, c.g, c.b, c.a);
    int scx = (int)cam_x((float)cx), scy = (int)cam_y((float)cy), r = (int)cam_s(radius);
    if (r <= 0) return;
    for (int a = 0; a < 360; a += 2) {
        float rad = a * 0.0174533f;
        SDL_RenderDrawPoint(g_renderer, scx + (int)(cosf(rad) * r), scy + (int)(sinf(rad) * r));
    }
}

void DrawEllipse(int cx, int cy, float rh, float rv, Color c) {
    int rx = (int)cam_s(rh), ry = (int)cam_s(rv);
    if (rx <= 0 || ry <= 0) return;
    SDL_SetRenderDrawColor(g_renderer, c.r, c.g, c.b, c.a);
    int scx = (int)cam_x((float)cx), scy = (int)cam_y((float)cy);
    for (int y = -ry; y <= ry; y++) {
        int dx = (int)(rx * sqrtf(1.0f - (float)(y * y) / (float)(ry * ry)));
        SDL_RenderDrawLine(g_renderer, scx - dx, scy + y, scx + dx, scy + y);
    }
}

Texture2D LoadTexture(const char *fileName) {
    char full[256];
    Texture2D t = { NULL, 0, 0 };
    int w = 0, h = 0, ch = 0;
    unsigned char *px = stbi_load(ps4_path(fileName, full, sizeof(full)), &w, &h, &ch, 4);
    if (!px) return t;
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormatFrom(px, w, h, 32, w * 4, SDL_PIXELFORMAT_RGBA32);
    if (s) {
        t.tex = SDL_CreateTextureFromSurface(g_renderer, s);
        t.width = w;
        t.height = h;
        SDL_FreeSurface(s);
    }
    stbi_image_free(px);
    return t;
}

void UnloadTexture(Texture2D t) {
    if (t.tex) SDL_DestroyTexture(t.tex);
}

void DrawTexture(Texture2D t, int x, int y, Color tint) {
    if (!t.tex) return;
    SDL_SetTextureColorMod(t.tex, tint.r, tint.g, tint.b);
    SDL_SetTextureAlphaMod(t.tex, tint.a);
    SDL_Rect dst = { (int)cam_x((float)x), (int)cam_y((float)y), (int)cam_s((float)t.width), (int)cam_s((float)t.height) };
    SDL_RenderCopy(g_renderer, t.tex, NULL, &dst);
    if (tint.a != 255) SDL_SetTextureAlphaMod(t.tex, 255);
}

void DrawTextureV(Texture2D t, Vector2 p, Color tint) {
    DrawTexture(t, (int)p.x, (int)p.y, tint);
}

void DrawTextureRec(Texture2D t, Rectangle src, Vector2 pos, Color tint) {
    DrawTexturePro(t, src, (Rectangle){ pos.x, pos.y, fabsf(src.width), fabsf(src.height) }, (Vector2){0, 0}, 0.0f, tint);
}

void DrawTexturePro(Texture2D t, Rectangle source, Rectangle dest, Vector2 origin, float rotation, Color tint) {
    if (!t.tex) return;
    SDL_SetTextureColorMod(t.tex, tint.r, tint.g, tint.b);
    SDL_SetTextureAlphaMod(t.tex, tint.a);
    SDL_RendererFlip flip = SDL_FLIP_NONE;
    if (source.width < 0)  { flip = (SDL_RendererFlip)(flip | SDL_FLIP_HORIZONTAL); source.width = -source.width; }
    if (source.height < 0) { flip = (SDL_RendererFlip)(flip | SDL_FLIP_VERTICAL);   source.height = -source.height; }
    SDL_Rect src = { (int)source.x, (int)source.y, (int)source.width, (int)source.height };
    SDL_Rect dst = {
        (int)cam_x(dest.x - origin.x),
        (int)cam_y(dest.y - origin.y),
        (int)cam_s(dest.width),
        (int)cam_s(dest.height)
    };
    SDL_Point org = { (int)cam_s(origin.x), (int)cam_s(origin.y) };
    SDL_RenderCopyEx(g_renderer, t.tex, &src, &dst, (double)rotation, &org, flip);
    if (tint.a != 255) SDL_SetTextureAlphaMod(t.tex, 255);
}

static const uint8_t *get_glyph_8x8(char c) {
    if (c >= 'a' && c <= 'z') c -= 32;
    static const uint8_t font[][8] = {
        {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, {0x18,0x3C,0x66,0x66,0x7E,0x66,0x66,0x00},
        {0x7C,0x66,0x66,0x7C,0x66,0x66,0x7C,0x00}, {0x3C,0x66,0x60,0x60,0x60,0x66,0x3C,0x00},
        {0x78,0x6C,0x66,0x66,0x66,0x6C,0x78,0x00}, {0x7E,0x60,0x60,0x78,0x60,0x60,0x7E,0x00},
        {0x7E,0x60,0x60,0x78,0x60,0x60,0x60,0x00}, {0x3C,0x66,0x60,0x6E,0x66,0x66,0x3E,0x00},
        {0x66,0x66,0x66,0x7E,0x66,0x66,0x66,0x00}, {0x3C,0x18,0x18,0x18,0x18,0x18,0x3C,0x00},
        {0x1E,0x0C,0x0C,0x0C,0x6C,0x6C,0x38,0x00}, {0x66,0x6C,0x78,0x70,0x78,0x6C,0x66,0x00},
        {0x60,0x60,0x60,0x60,0x60,0x60,0x7E,0x00}, {0x63,0x77,0x7F,0x6B,0x63,0x63,0x63,0x00},
        {0x66,0x76,0x7E,0x7E,0x6E,0x66,0x66,0x00}, {0x3C,0x66,0x66,0x66,0x66,0x66,0x3C,0x00},
        {0x7C,0x66,0x66,0x7C,0x60,0x60,0x60,0x00}, {0x3C,0x66,0x66,0x66,0x6A,0x6C,0x36,0x00},
        {0x7C,0x66,0x66,0x7C,0x6C,0x66,0x66,0x00}, {0x3C,0x66,0x60,0x3C,0x06,0x66,0x3C,0x00},
        {0x7E,0x18,0x18,0x18,0x18,0x18,0x18,0x00}, {0x66,0x66,0x66,0x66,0x66,0x66,0x3C,0x00},
        {0x66,0x66,0x66,0x66,0x66,0x3C,0x18,0x00}, {0x63,0x63,0x63,0x6B,0x7F,0x77,0x63,0x00},
        {0x66,0x66,0x3C,0x18,0x3C,0x66,0x66,0x00}, {0x66,0x66,0x66,0x3C,0x18,0x18,0x18,0x00},
        {0x7E,0x06,0x0C,0x18,0x30,0x60,0x7E,0x00}, {0x3C,0x66,0x6E,0x76,0x66,0x66,0x3C,0x00},
        {0x18,0x38,0x18,0x18,0x18,0x18,0x7E,0x00}, {0x3C,0x66,0x06,0x0C,0x30,0x60,0x7E,0x00},
        {0x3C,0x66,0x06,0x1C,0x06,0x66,0x3C,0x00}, {0x0C,0x1C,0x3C,0x6C,0x7E,0x0C,0x0C,0x00},
        {0x7E,0x60,0x7C,0x06,0x06,0x66,0x3C,0x00}, {0x3C,0x60,0x7C,0x66,0x66,0x66,0x3C,0x00},
        {0x7E,0x66,0x0C,0x18,0x18,0x18,0x18,0x00}, {0x3C,0x66,0x66,0x3C,0x66,0x66,0x3C,0x00},
        {0x3C,0x66,0x66,0x3E,0x06,0x0C,0x38,0x00}, {0x00,0x18,0x18,0x00,0x18,0x18,0x00,0x00},
        {0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x00}, {0x00,0x00,0x00,0x7E,0x00,0x00,0x00,0x00},
        {0x00,0x00,0x00,0x00,0x00,0x00,0x7E,0x00}, {0x18,0x18,0x18,0x18,0x18,0x00,0x18,0x00},
        {0x0C,0x18,0x30,0x30,0x30,0x18,0x0C,0x00}, {0x30,0x18,0x0C,0x0C,0x0C,0x18,0x30,0x00},
        {0x02,0x06,0x0C,0x18,0x30,0x60,0x40,0x00},
    };
    if (c >= 'A' && c <= 'Z') return font[1 + (c - 'A')];
    if (c >= '0' && c <= '9') return font[27 + (c - '0')];
    static const uint8_t extra[][8] = {
        {0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x30}, // ,
        {0x3C,0x66,0x06,0x0C,0x18,0x00,0x18,0x00}, // ?
        {0x00,0x18,0x18,0x7E,0x18,0x18,0x00,0x00}, // +
        {0x62,0x66,0x0C,0x18,0x30,0x66,0x46,0x00}, // %
    };
    switch (c) {
        case ',': return extra[0];
        case '?': return extra[1];
        case '+': return extra[2];
        case '%': return extra[3];
        case ':': return font[37];
        case '.': return font[38];
        case '-': return font[39];
        case '_': return font[40];
        case '!': return font[41];
        case '(': return font[42];
        case ')': return font[43];
        case '/': return font[44];
        default:  return font[0];
    }
}

static SDL_Texture *g_font_tex = NULL;

static void build_font_atlas(void) {
    if (g_font_tex || !g_renderer) return;
    uint32_t px[128 * 8 * 8] = {0};
    for (int ch = 32; ch < 127; ch++) {
        const uint8_t *g = get_glyph_8x8((char)ch);
        int ox = (ch - 32) * 8;
        for (int r = 0; r < 8; r++) {
            for (int c = 0; c < 8; c++) {
                if (g[r] & (0x80 >> c)) px[r * (128 * 8) + ox + c] = 0xFFFFFFFF;
            }
        }
    }
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormatFrom(px, 128 * 8, 8, 32, 128 * 8 * 4, SDL_PIXELFORMAT_RGBA32);
    if (s) {
        g_font_tex = SDL_CreateTextureFromSurface(g_renderer, s);
        SDL_FreeSurface(s);
    }
}

const char *TextFormat(const char *text, ...) {
    static char b[4][256];
    static int idx = 0;
    char *buf = b[idx];
    idx = (idx + 1) % 4;
    va_list args;
    va_start(args, text);
    vsnprintf(buf, 256, text, args);
    va_end(args);
    return buf;
}

// Le um caractere UTF-8 (ASCII e Latin-1) e avanca o ponteiro
static int next_char(const unsigned char **p) {
    int c = *(*p)++;
    if (c < 128) return c;
    if ((c == 0xC2 || c == 0xC3) && (**p & 0xC0) == 0x80) return ((c & 0x1F) << 6) | (*(*p)++ & 0x3F);
    while ((**p & 0xC0) == 0x80) (*p)++;
    return ' ';
}

enum { ACC_NONE, ACC_AGUDO, ACC_GRAVE, ACC_CIRC, ACC_TIL, ACC_TREMA, ACC_CEDILHA };

// Separa letra acentuada em letra base + acento
static char split_accent(int c, int *acc) {
    *acc = ACC_NONE;
    if (c < 128) return (char)c;
    if (c >= 0xE0) c -= 0x20;  // minusculas -> maiusculas
    static const struct { unsigned char code; char base; unsigned char acc; } map[] = {
        {0xC0,'A',ACC_GRAVE}, {0xC1,'A',ACC_AGUDO}, {0xC2,'A',ACC_CIRC}, {0xC3,'A',ACC_TIL},
        {0xC7,'C',ACC_CEDILHA}, {0xC9,'E',ACC_AGUDO}, {0xCA,'E',ACC_CIRC}, {0xCD,'I',ACC_AGUDO},
        {0xD3,'O',ACC_AGUDO}, {0xD4,'O',ACC_CIRC}, {0xD5,'O',ACC_TIL}, {0xDA,'U',ACC_AGUDO},
        {0xDC,'U',ACC_TREMA},
    };
    for (size_t i = 0; i < sizeof(map) / sizeof(map[0]); i++) {
        if (map[i].code == c) { *acc = map[i].acc; return map[i].base; }
    }
    return ' ';
}

// Pixels do acento em coordenadas da celula 8x8 (y negativo = acima da letra)
static void draw_accent(int acc, float x, float y, float px, Color c) {
    static const signed char pts[][4][2] = {
        {{0}},
        {{4,-1},{5,-2},{3,-1},{4,-2}},
        {{3,-1},{2,-2},{4,-1},{3,-2}},
        {{2,-1},{3,-2},{4,-2},{5,-1}},
        {{2,-1},{3,-2},{4,-1},{5,-2}},
        {{2,-2},{2,-2},{5,-2},{5,-2}},
        {{4,7},{4,7},{3,8},{2,8}},
    };
    if (acc == ACC_NONE) return;
    int s = (px < 1.0f) ? 1 : (int)ceilf(px);
    SDL_SetRenderDrawColor(g_renderer, c.r, c.g, c.b, c.a);
    for (int i = 0; i < 4; i++) {
        SDL_Rect r = { (int)(x + pts[acc][i][0] * px), (int)(y + pts[acc][i][1] * px), s, s };
        SDL_RenderFillRect(g_renderer, &r);
    }
}

int MeasureText(const char *text, int fontSize) {
    if (!text) return 0;
    int scale = (fontSize / 8 < 1) ? 1 : fontSize / 8;
    const unsigned char *p = (const unsigned char *)text;
    int n = 0;
    while (*p) { next_char(&p); n++; }
    return n * 8 * scale;
}

void DrawText(const char *text, int posX, int posY, int fontSize, Color c) {
    if (!text) return;
    if (!g_font_tex) build_font_atlas();
    if (!g_font_tex) return;
    SDL_SetTextureColorMod(g_font_tex, c.r, c.g, c.b);
    SDL_SetTextureAlphaMod(g_font_tex, c.a);
    int scale = (fontSize / 8 < 1) ? 1 : fontSize / 8;
    float size = cam_s(8.0f * scale);
    float x = cam_x((float)posX), y = cam_y((float)posY);
    const unsigned char *p = (const unsigned char *)text;
    while (*p) {
        int acc;
        unsigned char ch = (unsigned char)split_accent(next_char(&p), &acc);
        if (ch < 32 || ch >= 127) ch = 32;
        SDL_Rect src = { (ch - 32) * 8, 0, 8, 8 };
        SDL_Rect dst = { (int)x, (int)y, (int)size, (int)size };
        SDL_RenderCopy(g_renderer, g_font_tex, &src, &dst);
        draw_accent(acc, x, y, size / 8.0f, c);
        x += size;
    }
}

bool CheckCollisionRecs(Rectangle r1, Rectangle r2) {
    return (r1.x < r2.x + r2.width && r1.x + r1.width > r2.x && r1.y < r2.y + r2.height && r1.y + r1.height > r2.y);
}

bool CheckCollisionPointRec(Vector2 p, Rectangle r) {
    return (p.x >= r.x && p.x <= r.x + r.width && p.y >= r.y && p.y <= r.y + r.height);
}

bool CheckCollisionCircles(Vector2 c1, float r1, Vector2 c2, float r2) {
    float dx = c2.x - c1.x, dy = c2.y - c1.y;
    return (dx * dx + dy * dy) <= ((r1 + r2) * (r1 + r2));
}

bool CheckCollisionCircleRec(Vector2 c, float r, Rectangle rec) {
    float cx = (c.x < rec.x) ? rec.x : ((c.x > rec.x + rec.width) ? rec.x + rec.width : c.x);
    float cy = (c.y < rec.y) ? rec.y : ((c.y > rec.y + rec.height) ? rec.y + rec.height : c.y);
    float dx = c.x - cx, dy = c.y - cy;
    return (dx * dx + dy * dy) <= (r * r);
}

int GetRandomValue(int min, int max) {
    if (min > max) { int t = max; max = min; min = t; }
    return (rand() % (abs(max - min) + 1) + min);
}

#define MAX_ACTIVE_SOUNDS 8
#define AUDIO_FREQ 48000
#define AUDIO_FMT  AUDIO_S16LSB
#define AUDIO_CH   2

typedef struct {
    Uint8 *buf;
    Uint32 len;
    Uint32 pos;
    bool active;
} ActiveVoice;

static SDL_AudioDeviceID g_audio_dev = 0;
static ActiveVoice g_voices[MAX_ACTIVE_SOUNDS] = {0};
static Music *g_current_music = NULL;

// Musicas paradas pelo jogo: UpdateMusicStream nao deve reinicia-las
#define MAX_STOPPED 8
static const Uint8 *g_stopped[MAX_STOPPED] = {0};

static bool is_stopped(const Uint8 *buf) {
    for (int i = 0; i < MAX_STOPPED; i++) if (g_stopped[i] == buf) return true;
    return false;
}

static void set_stopped(const Uint8 *buf, bool stopped) {
    for (int i = 0; i < MAX_STOPPED; i++) if (g_stopped[i] == buf) g_stopped[i] = NULL;
    if (!stopped) return;
    for (int i = 0; i < MAX_STOPPED; i++) if (!g_stopped[i]) { g_stopped[i] = buf; return; }
}

static bool load_wav_converted(const char *fileName, Uint8 **out_buf, Uint32 *out_len) {
    char full[256];
    SDL_AudioSpec sp;
    Uint8 *wav_buf = NULL;
    Uint32 wav_len = 0;

    if (!SDL_LoadWAV(ps4_path(fileName, full, sizeof(full)), &sp, &wav_buf, &wav_len)) {
        return false;
    }

    if (sp.freq == AUDIO_FREQ && sp.format == AUDIO_FMT && sp.channels == AUDIO_CH) {
        *out_buf = wav_buf;
        *out_len = wav_len;
        return true;
    }

    SDL_AudioCVT cvt;
    if (SDL_BuildAudioCVT(&cvt, sp.format, sp.channels, sp.freq, AUDIO_FMT, AUDIO_CH, AUDIO_FREQ) < 0) {
        SDL_FreeWAV(wav_buf);
        return false;
    }

    cvt.len = (int)wav_len;
    cvt.buf = (Uint8 *)SDL_malloc((size_t)cvt.len * (size_t)cvt.len_mult);
    if (!cvt.buf) {
        SDL_FreeWAV(wav_buf);
        return false;
    }

    memcpy(cvt.buf, wav_buf, wav_len);
    SDL_FreeWAV(wav_buf);

    if (SDL_ConvertAudio(&cvt) < 0) {
        SDL_free(cvt.buf);
        return false;
    }

    *out_buf = cvt.buf;
    *out_len = (Uint32)cvt.len_cvt;
    return true;
}

static float g_music_volume = 0.5f;

void SetMusicVolume(Music music, float volume) {
    (void)music;
    if (volume < 0.0f) volume = 0.0f;
    if (volume > 1.0f) volume = 1.0f;
    g_music_volume = volume;
}

Image LoadImage(const char *fileName) {
    char full[256];
    Image img = { NULL, 0, 0, 1, 0 };
    int w = 0, h = 0, ch = 0;
    unsigned char *px = stbi_load(ps4_path(fileName, full, sizeof(full)), &w, &h, &ch, 4);
    if (!px) return img;
    img.data = px;
    img.width = w;
    img.height = h;
    return img;
}

void UnloadImage(Image image) {
    if (image.data) {
        free(image.data);
    }
}

void ImageResize(Image *image, int newWidth, int newHeight) {
    if (!image || !image->data || image->width <= 0 || image->height <= 0 || newWidth <= 0 || newHeight <= 0) return;

    unsigned char *resized = (unsigned char *)malloc((size_t)newWidth * (size_t)newHeight * 4u);
    if (!resized) return;

    for (int y = 0; y < newHeight; y++) {
        int sy = (y * image->height) / newHeight;
        for (int x = 0; x < newWidth; x++) {
            int sx = (x * image->width) / newWidth;
            const unsigned char *src = image->data + ((size_t)sy * (size_t)image->width + (size_t)sx) * 4u;
            unsigned char *dst = resized + ((size_t)y * (size_t)newWidth + (size_t)x) * 4u;
            memcpy(dst, src, 4u);
        }
    }

    free(image->data);
    image->data = resized;
    image->width = newWidth;
    image->height = newHeight;
}

Texture2D LoadTextureFromImage(Image image) {
    Texture2D t = { NULL, 0, 0 };
    if (!image.data || image.width <= 0 || image.height <= 0 || !g_renderer) return t;

    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormatFrom(
        image.data, image.width, image.height, 32, image.width * 4, SDL_PIXELFORMAT_RGBA32
    );
    if (s) {
        t.tex = SDL_CreateTextureFromSurface(g_renderer, s);
        t.width = image.width;
        t.height = image.height;
        SDL_FreeSurface(s);
    }
    return t;
}

static void audio_callback(void *u, Uint8 *stream, int len) {
    (void)u;
    SDL_memset(stream, 0, (size_t)len);

    if (g_current_music && g_current_music->playing && g_current_music->buf && g_current_music->len > 0) {
        int rem = len;
        Uint8 *dst = stream;
        while (rem > 0) {
            Uint32 av = g_current_music->len - g_current_music->pos;
            Uint32 ch = ((Uint32)rem < av) ? (Uint32)rem : av;
            int music_vol = (int)(SDL_MIX_MAXVOLUME * g_music_volume);
            SDL_MixAudioFormat(dst, g_current_music->buf + g_current_music->pos, AUDIO_FMT, ch, music_vol);
            g_current_music->pos += ch;
            dst += ch;
            rem -= (int)ch;
            if (g_current_music->pos >= g_current_music->len) g_current_music->pos = 0;
        }
    }

    for (int i = 0; i < MAX_ACTIVE_SOUNDS; i++) {
        if (!g_voices[i].active) continue;
        Uint32 av = g_voices[i].len - g_voices[i].pos;
        Uint32 ch = ((Uint32)len < av) ? (Uint32)len : av;
        SDL_MixAudioFormat(stream, g_voices[i].buf + g_voices[i].pos, AUDIO_FMT, ch, SDL_MIX_MAXVOLUME);
        g_voices[i].pos += ch;
        if (g_voices[i].pos >= g_voices[i].len) g_voices[i].active = false;
    }
}

void InitAudioDevice(void) {
    SDL_InitSubSystem(SDL_INIT_AUDIO);
    SDL_AudioSpec want = {
        .freq = AUDIO_FREQ,
        .format = AUDIO_FMT,
        .channels = AUDIO_CH,
        .samples = 2048,
        .callback = audio_callback
    };
    g_audio_dev = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0);
    if (g_audio_dev > 0) SDL_PauseAudioDevice(g_audio_dev, 0);
}

void CloseAudioDevice(void) {
    if (g_audio_dev > 0) {
        SDL_CloseAudioDevice(g_audio_dev);
        g_audio_dev = 0;
    }
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

Sound LoadSound(const char *f) {
    Sound s = { NULL, 0 };
    load_wav_converted(f, &s.buf, &s.len);
    return s;
}

void UnloadSound(Sound s) {
    if (!s.buf) return;
    StopSound(s);
    SDL_free(s.buf);
}

void PlaySound(Sound s) {
    if (!s.buf || g_audio_dev == 0) return;
    SDL_LockAudioDevice(g_audio_dev);
    for (int i = 0; i < MAX_ACTIVE_SOUNDS; i++) {
        if (!g_voices[i].active) {
            g_voices[i] = (ActiveVoice){ s.buf, s.len, 0, true };
            break;
        }
    }
    SDL_UnlockAudioDevice(g_audio_dev);
}

void StopSound(Sound s) {
    if (!s.buf || g_audio_dev == 0) return;
    SDL_LockAudioDevice(g_audio_dev);
    for (int i = 0; i < MAX_ACTIVE_SOUNDS; i++) {
        if (g_voices[i].buf == s.buf) g_voices[i].active = false;
    }
    SDL_UnlockAudioDevice(g_audio_dev);
}

Music LoadMusicStream(const char *f) {
    Music m = { NULL, 0, 0, false };
    load_wav_converted(f, &m.buf, &m.len);
    return m;
}

void UnloadMusicStream(Music m) {
    if (!m.buf) return;
    if (g_current_music && g_current_music->buf == m.buf) {
        StopMusicStream(m);
        g_current_music = NULL;
    }
    set_stopped(m.buf, false);
    SDL_free(m.buf);
}

void PlayMusicStream(Music m) {
    if (!m.buf || g_audio_dev == 0) return;
    static Music trk;
    set_stopped(m.buf, false);
    SDL_LockAudioDevice(g_audio_dev);
    trk = m;
    trk.playing = true;
    g_current_music = &trk;
    SDL_UnlockAudioDevice(g_audio_dev);
}

void StopMusicStream(Music m) {
    if (!m.buf || g_audio_dev == 0) return;
    set_stopped(m.buf, true);
    SDL_LockAudioDevice(g_audio_dev);
    if (g_current_music && g_current_music->buf == m.buf) {
        g_current_music->playing = false;
        g_current_music->pos = 0;
    }
    SDL_UnlockAudioDevice(g_audio_dev);
}

void UpdateMusicStream(Music m) {
    if (!m.buf || g_audio_dev == 0 || is_stopped(m.buf)) return;
    if (!g_current_music || g_current_music->buf != m.buf || !g_current_music->playing) {
        PlayMusicStream(m);
    }
}

bool IsMusicStreamPlaying(Music m) {
    return (g_current_music && g_current_music->buf == m.buf && g_current_music->playing);
}

static SDL_Texture *g_map_cache = NULL;

void BeginMapCache(int w, int h) {
    if (g_map_cache) {
        SDL_DestroyTexture(g_map_cache);
        g_map_cache = NULL;
    }
    g_map_cache = SDL_CreateTexture(g_renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, w, h);
    if (g_map_cache) {
        SDL_SetRenderTarget(g_renderer, g_map_cache);
        SDL_SetRenderDrawColor(g_renderer, 245, 245, 245, 255);
        SDL_RenderClear(g_renderer);
    }
}

void EndMapCache(void) {
    if (g_map_cache) SDL_SetRenderTarget(g_renderer, NULL);
}

bool DrawMapCache(void) {
    if (!g_map_cache) return false;
    SDL_RenderCopy(g_renderer, g_map_cache, NULL, NULL);
    return true;
}

void ResetMapCache(void) {
    if (g_map_cache) {
        SDL_DestroyTexture(g_map_cache);
        g_map_cache = NULL;
    }
}

void DrawTextureEx(Texture2D texture, Vector2 position, float rotation, float scale, Color tint) {
    Rectangle src = { 0.0f, 0.0f, (float)texture.width, (float)texture.height };
    Rectangle dst = { position.x, position.y, (float)texture.width * scale, (float)texture.height * scale };
    DrawTexturePro(texture, src, dst, (Vector2){ 0.0f, 0.0f }, rotation, tint);
}

Vector2 GetMousePosition(void) { return g_mouse; }
int GetMouseX(void) { return (int)g_mouse.x; }
int GetMouseY(void) { return (int)g_mouse.y; }
Vector2 GetMouseDelta(void) { return (Vector2){ g_mouse.x - g_mouse_prev.x, g_mouse.y - g_mouse_prev.y }; }
void SetMousePosition(int x, int y) { g_mouse = g_mouse_prev = (Vector2){ (float)x, (float)y }; }

bool IsMouseButtonDown(int b)     { return b >= 0 && b < 3 && g_curr_mouse[b]; }
bool IsMouseButtonUp(int b)       { return !IsMouseButtonDown(b); }
bool IsMouseButtonPressed(int b)  { return b >= 0 && b < 3 && g_curr_mouse[b] && !g_prev_mouse[b]; }
bool IsMouseButtonReleased(int b) { return b >= 0 && b < 3 && !g_curr_mouse[b] && g_prev_mouse[b]; }
float GetMouseWheelMove(void) { return 0.0f; }

void SetMouseCursor(int cursor) { g_cursor_shape = cursor; }
void ShowCursor(void) { g_cursor_visible = true; }
void HideCursor(void) { g_cursor_visible = false; }
bool IsCursorHidden(void) { return !g_cursor_visible; }