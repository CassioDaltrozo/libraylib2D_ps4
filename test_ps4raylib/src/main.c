#include "raylib.h"

#define CAT_WIDTH 120
#define CAT_HEIGHT 120

#define SCREEN_WIDTH 1920
#define SCREEN_HEIGHT 1080

//ISTO VAI FAZER UM QUADRADINHO APARECENDO E BATENDO NOS CANTOS DA TELA

typedef struct Cat {
    Vector2 position;
    Vector2 velocity;
    Vector2 hitbox;
    float speed;
} Cat;

int main(void) {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Teste libraylib2D PS4");
    InitAudioDevice();

    Cat my_cat = {
        .position = (Vector2){0.0f, 0.0f},
        .velocity = (Vector2){120.0f, 120.0f},
        .hitbox = (Vector2){CAT_WIDTH, CAT_HEIGHT},
        .speed = 1.0f,
    };

    Texture2D tex = LoadTexture("assets/sprite.png");
    Music bgm = LoadMusicStream("assets/bgm.wav");

    PlayMusicStream(bgm);
    Camera2D cam = {
        .target = (Vector2){0.0f, 0.0f},
        .offset = (Vector2){0.0f, 0.0f},
        .rotation = 0.0f,
        .zoom = 0.0f,
    };

    SetTargetFPS(60);

    while (!WindowShouldClose()) {
        UpdateMusicStream(bgm);
        float delta_time = GetFrameTime();

        my_cat.position.x += delta_time * my_cat.velocity.x * my_cat.speed;
        my_cat.position.y += delta_time * my_cat.velocity.y * my_cat.speed;

        if (my_cat.position.x < 0.0f) {
            my_cat.position.x = 0.0f;
            my_cat.velocity.x *= -1.0f;
        } else if (my_cat.position.x + CAT_WIDTH > SCREEN_WIDTH) {
            my_cat.position.x = SCREEN_WIDTH - CAT_WIDTH;
            my_cat.velocity.x *= -1.0f;
        }

        if (my_cat.position.y < 0.0f) {
            my_cat.position.y = 0.0f;
            my_cat.velocity.y *= -1.0f;
        } else if (my_cat.position.y + CAT_HEIGHT > SCREEN_HEIGHT) {
            my_cat.position.y = SCREEN_HEIGHT - CAT_HEIGHT;
            my_cat.velocity.y *= -1.0f;
        }

        BeginDrawing();
        ClearBackground((Color){20, 20, 28, 255});

        BeginMode2D(cam);
        DrawRectangle((int)my_cat.position.x, (int)my_cat.position.y, CAT_WIDTH, CAT_HEIGHT, (Color){220, 70, 70, 255});
        if (tex.tex != 0) {
            DrawTexture(tex, (int)my_cat.position.x, (int)my_cat.position.y, (Color){255, 255, 255, 255});
        }
        EndMode2D();

        DrawText(TextFormat("FPS: %d", GetFPS()), 20, 20, 16, (Color){255, 255, 255, 255});
        EndDrawing();
    }

    UnloadMusicStream(bgm);
    UnloadTexture(tex);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
