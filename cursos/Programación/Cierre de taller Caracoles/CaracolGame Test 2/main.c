#include "config.h"
#include "src/core/game.h"
#include "src/rendering/renderer.h"

#include "raylib.h"

int main(void)
{
    Game game;
    Renderer renderer;

    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(GAME_WIDTH, GAME_HEIGHT, GAME_TITLE);
    if (!IsWindowReady()) return 1;
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    game_init(&game);
    if (!renderer_init(&renderer)) {
        CloseWindow();
        return 1;
    }

    while (!WindowShouldClose() && game.screen != SCREEN_EXIT) {
        float deltaTime = GetFrameTime();
        if (deltaTime > 0.05f) deltaTime = 0.05f;
        game_update(&game, deltaTime);
        renderer_update(&renderer, &game, deltaTime);
        renderer_draw(&renderer, &game);
    }

    game_persist(&game);
    renderer_shutdown(&renderer);
    CloseWindow();
    return 0;
}
