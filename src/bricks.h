#ifndef BRICKS_H
#define BRICKS_H

#include "game.h"

Brick *bricks_create_level(int level, int *out_count, int *out_capacity);
void bricks_destroy(Brick *bricks);
int bricks_remaining(const Brick *bricks, int count);
void bricks_draw(const Brick *bricks, int count);

#endif
