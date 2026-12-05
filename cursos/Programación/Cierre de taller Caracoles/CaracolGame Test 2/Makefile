CC ?= gcc
CFLAGS ?= -std=c99 -O2 -Wall -Wextra -Wpedantic
RAYLIB_CFLAGS ?=
RAYLIB_LIBS ?= -lraylib

CORE = src/core/random.c src/race/race.c src/persistence/player.c
GAME = main.c src/core/game.c src/rendering/renderer.c $(CORE)

ifeq ($(OS),Windows_NT)
PLATFORM_LIBS = -lopengl32 -lgdi32 -lwinmm
else
PLATFORM_LIBS = -lm -lpthread -ldl -lrt -lX11
endif

.PHONY: all test clean

all: caracol-game

caracol-game: $(GAME)
	$(CC) $(CFLAGS) $(RAYLIB_CFLAGS) -I. $(GAME) -o $@ $(RAYLIB_LIBS) $(PLATFORM_LIBS)

test-race: tests/test_race.c src/race/race.c src/core/random.c
	$(CC) $(CFLAGS) -I. $^ -o $@

test-player: tests/test_player.c src/persistence/player.c
	$(CC) $(CFLAGS) -I. $^ -o $@

test: test-race test-player
	./test-race
	./test-player

clean:
	rm -f caracol-game test-race test-player
