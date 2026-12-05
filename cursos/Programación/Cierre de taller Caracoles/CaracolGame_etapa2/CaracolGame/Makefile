# Etapa 2: motor matematico + pruebas + demo de consola (sin raylib).
# Linux/MinGW:  make test | make demo | make clean
CC      ?= gcc
CFLAGS  ?= -std=c99 -Wall -Wextra -pedantic -O2
INC      = -I. -Isrc
ENGINE   = src/core/random.c src/race/snail.c src/race/race.c \
           src/race/ranking.c src/race/report.c

all: build/test_engine build/cli_demo

build:
	mkdir -p build

build/test_engine: build tests/test_engine.c $(ENGINE)
	$(CC) $(CFLAGS) $(INC) tests/test_engine.c $(ENGINE) -o $@

build/cli_demo: build tools/cli_demo.c $(ENGINE)
	$(CC) $(CFLAGS) $(INC) tools/cli_demo.c $(ENGINE) -o $@

test: build/test_engine
	./build/test_engine

demo: build/cli_demo
	./build/cli_demo

clean:
	rm -rf build
.PHONY: all test demo clean
