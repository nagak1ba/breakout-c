#include "bricks.h"

#include <stdlib.h>

#define BRICK_ROWS 5
#define BRICK_COLS 8
#define BRICK_GAP 6.0f
#define BRICK_OFFSET_X 44.0f
#define BRICK_OFFSET_Y (HUD_HEIGHT + 36.0f)
#define BRICK_WIDTH 84.0f
#define BRICK_HEIGHT 26.0f

static const int LEVEL_LAYOUTS[MAX_LEVELS][BRICK_ROWS][BRICK_COLS] = {
    {
        {2, 1, 1, 1, 1, 1, 1, 2},
        {1, 1, 1, 1, 1, 1, 1, 1},
        {1, 1, 0, 1, 1, 0, 1, 1},
        {0, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 0, 0, 0, 0, 0, 0}
    },
    {
        {2, 0, 2, 0, 0, 2, 0, 2},
        {1, 2, 1, 2, 2, 1, 2, 1},
        {0, 1, 0, 1, 1, 0, 1, 0},
        {1, 0, 1, 0, 0, 1, 0, 1},
        {0, 0, 0, 0, 0, 0, 0, 0}
    },
    {
        {2, 2, 2, 2, 2, 2, 2, 2},
        {2, 1, 1, 2, 2, 1, 1, 2},
        {0, 2, 1, 1, 1, 1, 2, 0},
        {0, 0, 2, 1, 1, 2, 0, 0},
        {0, 0, 0, 2, 2, 0, 0, 0}
    }
};

Brick *bricks_create_level(int level, int *out_count, int *out_capacity) {
    if (!out_count || !out_capacity) {
        return NULL;
    }

    int idx = level - 1;
    if (idx < 0 || idx >= MAX_LEVELS) {
        *out_count = 0;
        *out_capacity = 0;
        return NULL;
    }

    int needed = 0;
    for (int r = 0; r < BRICK_ROWS; r++) {
        for (int c = 0; c < BRICK_COLS; c++) {
            if (LEVEL_LAYOUTS[idx][r][c] > 0) {
                needed++;
            }
        }
    }

    if (needed == 0) {
        *out_count = 0;
        *out_capacity = 0;
        return NULL;
    }

    Brick *bricks = calloc((size_t)needed, sizeof(Brick));
    if (!bricks) {
        *out_count = 0;
        *out_capacity = 0;
        return NULL;
    }

    int n = 0;
    for (int r = 0; r < BRICK_ROWS; r++) {
        for (int c = 0; c < BRICK_COLS; c++) {
            int hp = LEVEL_LAYOUTS[idx][r][c];
            if (hp <= 0) {
                continue;
            }
            bricks[n].pos.x = BRICK_OFFSET_X + (float)c * (BRICK_WIDTH + BRICK_GAP);
            bricks[n].pos.y = BRICK_OFFSET_Y + (float)r * (BRICK_HEIGHT + BRICK_GAP);
            bricks[n].width = BRICK_WIDTH;
            bricks[n].height = BRICK_HEIGHT;
            bricks[n].hp = hp;
            bricks[n].max_hp = hp;
            bricks[n].has_powerup = 0;
            bricks[n].active = 1;
            n++;
        }
    }

    bricks[needed / 2].has_powerup = 1;

    *out_count = n;
    *out_capacity = needed;
    return bricks;
}

void bricks_destroy(Brick *bricks) {
    free(bricks);
}

int bricks_remaining(const Brick *bricks, int count) {
    if (!bricks || count <= 0) {
        return 0;
    }

    int remaining = 0;
    for (int i = 0; i < count; i++) {
        if (bricks[i].active) {
            remaining++;
        }
    }
    return remaining;
}

void bricks_draw(const Brick *bricks, int count) {
    if (!bricks || count <= 0) {
        return;
    }

    for (int i = 0; i < count; i++) {
        const Brick *b = &bricks[i];
        if (!b->active) {
            continue;
        }

        Color fill = BLUE;
        if (b->max_hp == 2 && b->hp == 2) {
            fill = MAROON;
        } else if (b->max_hp == 2 && b->hp == 1) {
            fill = ORANGE;
        }

        Rectangle rect = { b->pos.x, b->pos.y, b->width, b->height };
        DrawRectangleRec(rect, fill);
        DrawRectangleLinesEx(rect, 2.0f, DARKGRAY);

        if (b->has_powerup) {
            DrawCircle(
                (int)(b->pos.x + b->width * 0.5f),
                (int)(b->pos.y + b->height * 0.5f),
                5.0f,
                LIME
            );
        }
    }
}
