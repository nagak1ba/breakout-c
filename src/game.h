#ifndef GAME_H
#define GAME_H

#include <raylib.h>

#define SCREEN_WIDTH 800
#define SCREEN_HEIGHT 600
#define HUD_HEIGHT 40
#define MAX_LEVELS 3
#define INITIAL_LIVES 3
#define DT_MAX 0.05f
#define BALL_SUBSTEPS 4

#define PADDLE_BASE_WIDTH 110.0f
#define PADDLE_WIDE_WIDTH 176.0f
#define PADDLE_HEIGHT 16.0f
#define PADDLE_SPEED 460.0f
#define PADDLE_Y (SCREEN_HEIGHT - 44.0f)

#define BALL_RADIUS 8.0f
#define BALL_SPEED 380.0f
#define BALL_MAX_BOUNCE_ANGLE 1.04719755f

#define POWERUP_SIZE 20.0f
#define POWERUP_FALL_SPEED 150.0f
#define POWERUP_DURATION 8.0f

#define SCORE_PER_BRICK 10

typedef struct Vec2 {
    float x;
    float y;
} Vec2;

typedef enum GameScreen {
    SCREEN_START = 0,
    SCREEN_PLAYING,
    SCREEN_PAUSED,
    SCREEN_GAMEOVER,
    SCREEN_WIN
} GameScreen;

typedef struct Paddle {
    Vec2 pos;
    float width;
    float base_width;
    float height;
    float speed;
} Paddle;

typedef struct Ball {
    Vec2 pos;
    Vec2 vel;
    float radius;
    float speed;
    int launched;
} Ball;

typedef struct Brick {
    Vec2 pos;
    float width;
    float height;
    int hp;
    int max_hp;
    int has_powerup;
    int active;
} Brick;

typedef struct PowerUp {
    Vec2 pos;
    float size;
    float fall_speed;
    int active;
    float effect_timer;
} PowerUp;

typedef struct GameState {
    GameScreen screen;
    Paddle *paddle;
    Ball *ball;
    Brick *bricks;
    int brick_count;
    int brick_capacity;
    PowerUp *powerup;
    int score;
    int lives;
    int level;
} GameState;

GameState *game_create(void);
void game_destroy(GameState *state);
void game_reset(GameState *state);
int game_load_level(GameState *state, int level);
void game_handle_input(GameState *state);
void game_update(GameState *state, float dt);
void game_draw(const GameState *state);

#endif
