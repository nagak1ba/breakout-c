#include "game.h"
#include "bricks.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static void clamp_paddle(Paddle *paddle) {
    if (!paddle) {
        return;
    }
    if (paddle->pos.x < 0.0f) {
        paddle->pos.x = 0.0f;
    }
    if (paddle->pos.x + paddle->width > (float)SCREEN_WIDTH) {
        paddle->pos.x = (float)SCREEN_WIDTH - paddle->width;
    }
}

static void reset_ball_on_paddle(GameState *state) {
    if (!state || !state->ball || !state->paddle) {
        return;
    }
    state->ball->launched = 0;
    state->ball->vel.x = 0.0f;
    state->ball->vel.y = 0.0f;
    state->ball->pos.x = state->paddle->pos.x + state->paddle->width * 0.5f;
    state->ball->pos.y = state->paddle->pos.y - state->ball->radius;
}

static void reset_powerup_and_paddle_width(GameState *state) {
    if (!state || !state->powerup || !state->paddle) {
        return;
    }
    state->powerup->active = 0;
    state->powerup->effect_timer = 0.0f;
    state->paddle->width = state->paddle->base_width;
    clamp_paddle(state->paddle);
}

static void launch_ball(Ball *ball) {
    if (!ball || ball->launched) {
        return;
    }
    ball->launched = 1;
    ball->vel.x = ball->speed * 0.35f;
    ball->vel.y = -sqrtf(ball->speed * ball->speed - ball->vel.x * ball->vel.x);
}

static void resolve_ball_walls(GameState *state) {
    Ball *ball = state->ball;

    if (ball->pos.x - ball->radius < 0.0f) {
        ball->pos.x = ball->radius;
        ball->vel.x = fabsf(ball->vel.x);
    } else if (ball->pos.x + ball->radius > (float)SCREEN_WIDTH) {
        ball->pos.x = (float)SCREEN_WIDTH - ball->radius;
        ball->vel.x = -fabsf(ball->vel.x);
    }

    if (ball->pos.y - ball->radius < (float)HUD_HEIGHT) {
        ball->pos.y = (float)HUD_HEIGHT + ball->radius;
        ball->vel.y = fabsf(ball->vel.y);
    }
}

static void resolve_ball_paddle(GameState *state) {
    Ball *ball = state->ball;
    Paddle *paddle = state->paddle;

    if (ball->vel.y <= 0.0f) {
        return;
    }

    float closest_x = fmaxf(paddle->pos.x, fminf(ball->pos.x, paddle->pos.x + paddle->width));
    float closest_y = fmaxf(paddle->pos.y, fminf(ball->pos.y, paddle->pos.y + paddle->height));
    float dx = ball->pos.x - closest_x;
    float dy = ball->pos.y - closest_y;

    if (dx * dx + dy * dy > ball->radius * ball->radius) {
        return;
    }

    ball->pos.y = paddle->pos.y - ball->radius;

    float center = paddle->pos.x + paddle->width * 0.5f;
    float hit = (ball->pos.x - center) / (paddle->width * 0.5f);
    if (hit < -1.0f) {
        hit = -1.0f;
    } else if (hit > 1.0f) {
        hit = 1.0f;
    }

    float angle = hit * BALL_MAX_BOUNCE_ANGLE;
    ball->vel.x = ball->speed * sinf(angle);
    ball->vel.y = -ball->speed * cosf(angle);
}

static void resolve_ball_bricks(GameState *state) {
    Ball *ball = state->ball;
    int hit_index = -1;
    float best_dist_sq = ball->radius * ball->radius;

    for (int i = 0; i < state->brick_count && i < state->brick_capacity; i++) {
        const Brick *b = &state->bricks[i];
        if (!b->active) {
            continue;
        }

        float closest_x = fmaxf(b->pos.x, fminf(ball->pos.x, b->pos.x + b->width));
        float closest_y = fmaxf(b->pos.y, fminf(ball->pos.y, b->pos.y + b->height));
        float dx = ball->pos.x - closest_x;
        float dy = ball->pos.y - closest_y;
        float dist_sq = dx * dx + dy * dy;

        if (dist_sq <= best_dist_sq) {
            best_dist_sq = dist_sq;
            hit_index = i;
        }
    }

    if (hit_index < 0) {
        return;
    }

    Brick *b = &state->bricks[hit_index];
    float overlap_left = (ball->pos.x + ball->radius) - b->pos.x;
    float overlap_right = (b->pos.x + b->width) - (ball->pos.x - ball->radius);
    float overlap_top = (ball->pos.y + ball->radius) - b->pos.y;
    float overlap_bottom = (b->pos.y + b->height) - (ball->pos.y - ball->radius);

    float min_x = (overlap_left < overlap_right) ? overlap_left : overlap_right;
    float min_y = (overlap_top < overlap_bottom) ? overlap_top : overlap_bottom;

    if (min_x < min_y) {
        if (overlap_left < overlap_right) {
            ball->pos.x -= overlap_left;
            ball->vel.x = -fabsf(ball->vel.x);
        } else {
            ball->pos.x += overlap_right;
            ball->vel.x = fabsf(ball->vel.x);
        }
    } else {
        if (overlap_top < overlap_bottom) {
            ball->pos.y -= overlap_top;
            ball->vel.y = -fabsf(ball->vel.y);
        } else {
            ball->pos.y += overlap_bottom;
            ball->vel.y = fabsf(ball->vel.y);
        }
    }

    b->hp--;
    if (b->hp <= 0) {
        b->active = 0;
        state->score += SCORE_PER_BRICK;

        if (b->has_powerup && !state->powerup->active) {
            state->powerup->active = 1;
            state->powerup->pos.x = b->pos.x + b->width * 0.5f - state->powerup->size * 0.5f;
            state->powerup->pos.y = b->pos.y + b->height * 0.5f - state->powerup->size * 0.5f;
        }
    }
}

static void check_level_clear(GameState *state) {
    if (bricks_remaining(state->bricks, state->brick_count) > 0) {
        return;
    }

    if (state->level >= MAX_LEVELS) {
        reset_powerup_and_paddle_width(state);
        state->screen = SCREEN_WIN;
    } else {
        if (!game_load_level(state, state->level + 1)) {
            state->screen = SCREEN_GAMEOVER;
        }
    }
}

GameState *game_create(void) {
    GameState *state = calloc(1, sizeof(GameState));
    if (!state) {
        return NULL;
    }

    state->paddle = calloc(1, sizeof(Paddle));
    state->ball = calloc(1, sizeof(Ball));
    state->powerup = calloc(1, sizeof(PowerUp));

    if (!state->paddle || !state->ball || !state->powerup) {
        game_destroy(state);
        return NULL;
    }

    state->paddle->base_width = PADDLE_BASE_WIDTH;
    state->paddle->width = PADDLE_BASE_WIDTH;
    state->paddle->height = PADDLE_HEIGHT;
    state->paddle->speed = PADDLE_SPEED;
    state->paddle->pos.x = ((float)SCREEN_WIDTH - state->paddle->width) * 0.5f;
    state->paddle->pos.y = PADDLE_Y;

    state->ball->radius = BALL_RADIUS;
    state->ball->speed = BALL_SPEED;

    state->powerup->size = POWERUP_SIZE;
    state->powerup->fall_speed = POWERUP_FALL_SPEED;

    state->screen = SCREEN_START;
    state->score = 0;
    state->lives = INITIAL_LIVES;
    state->level = 1;

    if (!game_load_level(state, 1)) {
        game_destroy(state);
        return NULL;
    }

    return state;
}

void game_destroy(GameState *state) {
    if (!state) {
        return;
    }
    bricks_destroy(state->bricks);
    free(state->powerup);
    free(state->ball);
    free(state->paddle);
    free(state);
}

int game_load_level(GameState *state, int level) {
    if (!state) {
        return 0;
    }

    int count = 0;
    int capacity = 0;
    Brick *next = bricks_create_level(level, &count, &capacity);
    if (!next) {
        return 0;
    }

    bricks_destroy(state->bricks);
    state->bricks = next;
    state->brick_count = count;
    state->brick_capacity = capacity;
    state->level = level;

    reset_powerup_and_paddle_width(state);
    reset_ball_on_paddle(state);
    return 1;
}

void game_reset(GameState *state) {
    if (!state) {
        return;
    }

    state->score = 0;
    state->lives = INITIAL_LIVES;
    state->paddle->width = state->paddle->base_width;
    state->paddle->pos.x = ((float)SCREEN_WIDTH - state->paddle->width) * 0.5f;
    state->paddle->pos.y = PADDLE_Y;

    if (game_load_level(state, 1)) {
        state->screen = SCREEN_PLAYING;
    } else {
        state->screen = SCREEN_GAMEOVER;
    }
}

void game_handle_input(GameState *state) {
    if (!state) {
        return;
    }

    if (state->screen == SCREEN_START) {
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
            game_reset(state);
        }
        return;
    }

    if (state->screen == SCREEN_GAMEOVER || state->screen == SCREEN_WIN) {
        if (IsKeyPressed(KEY_R) || IsKeyPressed(KEY_ENTER)) {
            game_reset(state);
        }
        return;
    }

    if (IsKeyPressed(KEY_P)) {
        state->screen = (state->screen == SCREEN_PLAYING) ? SCREEN_PAUSED : SCREEN_PLAYING;
        return;
    }

    if (state->screen == SCREEN_PAUSED) {
        if (IsKeyPressed(KEY_R)) {
            game_reset(state);
        }
        return;
    }

    if (IsKeyPressed(KEY_SPACE) && !state->ball->launched) {
        launch_ball(state->ball);
    }

    if (IsKeyPressed(KEY_R)) {
        game_reset(state);
        return;
    }

    if (IsKeyPressed(KEY_F2)) {
        for (int i = 0; i < state->brick_count && i < state->brick_capacity; i++) {
            state->bricks[i].active = 0;
        }
        check_level_clear(state);
    }
}

void game_update(GameState *state, float dt) {
    if (!state || state->screen != SCREEN_PLAYING) {
        return;
    }

    if (dt > DT_MAX) {
        dt = DT_MAX;
    }

    float move = 0.0f;
    if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)) {
        move -= 1.0f;
    }
    if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) {
        move += 1.0f;
    }

    state->paddle->pos.x += move * state->paddle->speed * dt;
    clamp_paddle(state->paddle);

    if (state->powerup->effect_timer > 0.0f) {
        state->powerup->effect_timer -= dt;
        if (state->powerup->effect_timer <= 0.0f) {
            state->powerup->effect_timer = 0.0f;
            state->paddle->width = state->paddle->base_width;
            clamp_paddle(state->paddle);
        }
    }

    if (state->powerup->active) {
        state->powerup->pos.y += state->powerup->fall_speed * dt;

        Rectangle p_rect = {
            state->powerup->pos.x, state->powerup->pos.y,
            state->powerup->size, state->powerup->size
        };
        Rectangle pad_rect = {
            state->paddle->pos.x, state->paddle->pos.y,
            state->paddle->width, state->paddle->height
        };

        if (CheckCollisionRecs(p_rect, pad_rect)) {
            state->powerup->active = 0;
            state->powerup->effect_timer = POWERUP_DURATION;
            state->paddle->width = PADDLE_WIDE_WIDTH;
            clamp_paddle(state->paddle);
        } else if (state->powerup->pos.y > (float)SCREEN_HEIGHT) {
            state->powerup->active = 0;
        }
    }

    if (!state->ball->launched) {
        state->ball->pos.x = state->paddle->pos.x + state->paddle->width * 0.5f;
        state->ball->pos.y = state->paddle->pos.y - state->ball->radius;
        return;
    }

    float sub_dt = dt / (float)BALL_SUBSTEPS;
    for (int s = 0; s < BALL_SUBSTEPS; s++) {
        state->ball->pos.x += state->ball->vel.x * sub_dt;
        state->ball->pos.y += state->ball->vel.y * sub_dt;

        resolve_ball_walls(state);
        resolve_ball_paddle(state);
        resolve_ball_bricks(state);

        if (state->ball->pos.y - state->ball->radius > (float)SCREEN_HEIGHT) {
            state->lives--;
            if (state->lives <= 0) {
                reset_powerup_and_paddle_width(state);
                state->screen = SCREEN_GAMEOVER;
            } else {
                reset_ball_on_paddle(state);
            }
            return;
        }

        check_level_clear(state);
        if (state->screen != SCREEN_PLAYING || !state->ball->launched) {
            return;
        }
    }
}

static void draw_centered_text(const char *text, int y, int font_size, Color color) {
    int width = MeasureText(text, font_size);
    DrawText(text, (SCREEN_WIDTH - width) / 2, y, font_size, color);
}

void game_draw(const GameState *state) {
    if (!state) {
        return;
    }

    BeginDrawing();
    ClearBackground(RAYWHITE);

    DrawRectangle(0, 0, SCREEN_WIDTH, HUD_HEIGHT, DARKGRAY);
    char hud[128];
    snprintf(hud, sizeof(hud), "Score: %d    Lives: %d    Level: %d/%d",
             state->score, state->lives, state->level, MAX_LEVELS);
    DrawText(hud, 16, 10, 20, WHITE);

    if (state->powerup->effect_timer > 0.0f) {
        char timer_text[48];
        snprintf(timer_text, sizeof(timer_text), "WIDE: %.1fs", state->powerup->effect_timer);
        DrawText(timer_text, SCREEN_WIDTH - 140, 10, 20, LIME);
    }

    bricks_draw(state->bricks, state->brick_count);

    if (state->powerup->active) {
        DrawRectangle(
            (int)state->powerup->pos.x, (int)state->powerup->pos.y,
            (int)state->powerup->size, (int)state->powerup->size,
            LIME
        );
        DrawRectangleLines(
            (int)state->powerup->pos.x, (int)state->powerup->pos.y,
            (int)state->powerup->size, (int)state->powerup->size,
            DARKGREEN
        );
    }

    Color paddle_color = (state->powerup->effect_timer > 0.0f) ? DARKGREEN : BLACK;
    DrawRectangle(
        (int)state->paddle->pos.x, (int)state->paddle->pos.y,
        (int)state->paddle->width, (int)state->paddle->height,
        paddle_color
    );

    DrawCircle(
        (int)state->ball->pos.x, (int)state->ball->pos.y,
        state->ball->radius, RED
    );

    if (state->screen == SCREEN_PLAYING && !state->ball->launched) {
        draw_centered_text("Press SPACE to launch", SCREEN_HEIGHT - 120, 20, GRAY);
    }

    if (state->screen == SCREEN_START) {
        DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, (Color){ 0, 0, 0, 150 });
        draw_centered_text("BREAKOUT", 210, 48, WHITE);
        draw_centered_text("Arrow keys / A-D to move  |  SPACE to launch  |  P to pause", 280, 18, LIGHTGRAY);
        draw_centered_text("Press ENTER or SPACE to start", 330, 22, YELLOW);
    } else if (state->screen == SCREEN_PAUSED) {
        DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, (Color){ 0, 0, 0, 140 });
        draw_centered_text("PAUSED", 250, 40, WHITE);
        draw_centered_text("Press P to resume  |  R to restart", 310, 20, LIGHTGRAY);
    } else if (state->screen == SCREEN_GAMEOVER) {
        char final_score[64];
        snprintf(final_score, sizeof(final_score), "Final Score: %d", state->score);
        DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, (Color){ 0, 0, 0, 160 });
        draw_centered_text("GAME OVER", 220, 44, RED);
        draw_centered_text(final_score, 285, 24, WHITE);
        draw_centered_text("Press R or ENTER to restart", 335, 20, YELLOW);
    } else if (state->screen == SCREEN_WIN) {
        char final_score[64];
        snprintf(final_score, sizeof(final_score), "Final Score: %d", state->score);
        DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, (Color){ 0, 0, 0, 160 });
        draw_centered_text("YOU WIN!", 220, 44, LIME);
        draw_centered_text(final_score, 285, 24, WHITE);
        draw_centered_text("Press R or ENTER to play again", 335, 20, YELLOW);
    }

    EndDrawing();
}
