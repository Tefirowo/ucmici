# Motor + pruebas + demo de consola (sin raylib):  make test | make demo
# Juego grafico (necesita raylib):                  make game
#   Windows (MinGW/w64devkit): make game RAYLIB_DIR=C:/raylib/raylib-5.5_win64_mingw-w64
#   Linux: instala raylib (o pasa RAYLIB_DIR=/ruta/a/raylib) y ejecuta make game
CC      ?= gcc
CFLAGS  ?= -std=c99 -Wall -Wextra -pedantic -O2
INC      = -I. -Isrc
ENGINE   = src/core/random.c src/core/pacing.c src/race/snail.c src/race/race.c \
           src/race/ranking.c src/race/report.c

ifeq ($(OS),Windows_NT)
  GAME_LIBS = -lraylib -lopengl32 -lgdi32 -lwinmm
  EXE = .exe
else
  GAME_LIBS = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
  EXE =
endif
ifneq ($(RAYLIB_DIR),)
  RL_INC = -I$(RAYLIB_DIR)/include
  RL_LIB = -L$(RAYLIB_DIR)/lib
endif
RENDER = src/core/assets.c src/rendering/leaf.c src/rendering/camera.c src/rendering/environment.c \
         src/rendering/sprites.c src/rendering/placeholders.c src/rendering/snail_actor.c \
         src/rendering/gnomes.c src/rendering/crowd.c src/rendering/renderer.c \
         src/rendering/galeria.c src/audio/audio_manager.c

all: build/test_engine build/test_pacing build/cli_demo

build:
	mkdir -p build

build/test_engine: build tests/test_engine.c $(ENGINE)
	$(CC) $(CFLAGS) $(INC) tests/test_engine.c $(ENGINE) -o $@

build/cli_demo: build tools/cli_demo.c $(ENGINE)
	$(CC) $(CFLAGS) $(INC) tools/cli_demo.c $(ENGINE) -o $@

build/test_pacing: build tests/test_pacing.c $(ENGINE)
	$(CC) $(CFLAGS) $(INC) tests/test_pacing.c $(ENGINE) -o $@

test: build/test_engine build/test_pacing
	./build/test_engine
	./build/test_pacing

demo: build/cli_demo
	./build/cli_demo

game: build main.c $(ENGINE) $(RENDER)
	$(CC) -std=c99 -Wall -Wextra -O2 $(INC) $(RL_INC) main.c $(ENGINE) $(RENDER) $(RL_LIB) $(GAME_LIBS) -o build/caracol$(EXE)
	@echo "Listo: build/caracol$(EXE)"

clean:
	rm -rf build
.PHONY: all test demo game clean
