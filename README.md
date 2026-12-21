# Breakout (C11 + raylib)

Solo implementation of the Final C Project: Breakout.

## Dependencies
- C11 compiler (`gcc`)
- `raylib`
- `make` (optional; direct `gcc` commands below also work)

### Windows (MSYS2 UCRT64)
```bash
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-raylib make
```

### Linux (Debian/Ubuntu)
```bash
sudo apt install build-essential libraylib-dev
```

## Build and Run

Using `make`:
```bash
make
./breakout        # or ./breakout.exe on Windows
```

Without `make` (Windows MSYS2 UCRT64):
```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 src/main.c src/game.c src/bricks.c -o breakout.exe -lraylib -lopengl32 -lgdi32 -lwinmm -lm
./breakout.exe
```

Without `make` (Linux):
```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 src/main.c src/game.c src/bricks.c -o breakout -lraylib -lm -lpthread -ldl -lrt -lX11
./breakout
```

## Memory Check (AddressSanitizer / Valgrind)

Linux:
```bash
make asan
./breakout
```
Or Valgrind:
```bash
gcc -std=c11 -g -O0 src/main.c src/game.c src/bricks.c -o breakout -lraylib -lm -lpthread -ldl -lrt -lX11
valgrind --leak-check=full ./breakout
```

Windows (MSYS2 UCRT64): note that standard MinGW `gcc` does not always ship ASan runtime; if unavailable, run the memory check in WSL/Linux with `make asan` or `valgrind`.

### Memory-check report
`[Paste your Valgrind or AddressSanitizer output here after running locally]`

## Controls
- `Left` / `Right` or `A` / `D`: Move paddle
- `Space`: Start game / launch ball
- `Enter`: Start game / restart after Game Over or Win
- `P`: Pause / resume
- `R`: Restart game
- `F2` (test mode): Clear remaining bricks in the current level using normal level-clear logic

## Data Structures
- `Vec2`: 2D position/velocity vector (`x`, `y`).
- `GameScreen`: Enum for `SCREEN_START`, `SCREEN_PLAYING`, `SCREEN_PAUSED`, `SCREEN_GAMEOVER`, and `SCREEN_WIN`.
- `Paddle`: Position, current/base width, height, and speed.
- `Ball`: Position, velocity, radius, speed, and `launched` flag.
- `Brick`: Position, dimensions, `hp`, `max_hp`, `has_powerup`, and `active` flag. Stored as a heap-allocated array sized to each level's exact brick count, freed and reallocated on every level change and restart.
- `PowerUp`: Falling pickup position, size, speed, `active` flag, and `effect_timer` for paddle widening.
- `GameState`: Top-level heap-allocated struct holding pointers to all entities, `brick_count`, `brick_capacity`, `screen`, `score`, `lives`, and `level`. Passed by pointer to game functions with zero global variables.

## Contribution
Solo project completed individually.

## Test Checklist
- [ ] Hit the paddle near its centre and near each end; verify different rebound directions.
- [ ] Strike brick sides, tops, and boundaries between adjacent bricks at the maximum allowed speed.
- [ ] Verify that a two-hit brick survives one hit (changes from maroon to orange) and that sustained overlap does not remove both hits immediately.
- [ ] Lose one ball and verify exactly one lost life; confirm bricks remain unchanged on relaunch.
- [ ] Clear all three layouts (or use `F2` test mode) and verify victory; lose all lives and verify game over.
- [ ] Catch the green power-up near a wall, wait for expiry, then restart while it is active.
- [ ] Change levels and restart repeatedly under a memory checker; confirm the brick array is freed each time with no leaks.
- [ ] Pause (`P`) and verify that the ball, pickups, and power-up timer stop.

## Known Issues
- None observed in design; verify locally with `raylib` window and memory checker.
