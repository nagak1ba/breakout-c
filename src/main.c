#include "game.h"

#include <stdio.h>

int main(void) {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Breakout");
    SetTargetFPS(60);

    GameState *state = game_create();
    if (!state) {
        fprintf(stderr, "Failed to allocate game state.\n");
        CloseWindow();
        return 1;
    }

    while (!WindowShouldClose()) {
        game_handle_input(state);
        game_update(state, GetFrameTime());
        game_draw(state);
    }

    game_destroy(state);
    CloseWindow();
    return 0;
}
