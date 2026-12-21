CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -O2
SRCS = src/main.c src/game.c src/bricks.c
TARGET = breakout

ifeq ($(OS),Windows_NT)
    LDFLAGS = -lraylib -lopengl32 -lgdi32 -lwinmm -lm
    TARGET = breakout.exe
else
    LDFLAGS = -lraylib -lm -lpthread -ldl -lrt -lX11
endif

.PHONY: all run asan clean

all: $(TARGET)

$(TARGET): $(SRCS) src/game.h src/bricks.h
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET) $(LDFLAGS)

run: $(TARGET)
	./$(TARGET)

asan: $(SRCS) src/game.h src/bricks.h
	$(CC) -std=c11 -Wall -Wextra -Wpedantic -g -O1 -fsanitize=address,undefined $(SRCS) -o $(TARGET) $(LDFLAGS)

clean:
	rm -f breakout breakout.exe
