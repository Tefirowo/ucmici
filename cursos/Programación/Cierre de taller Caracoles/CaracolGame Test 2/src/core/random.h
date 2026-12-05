#ifndef CARACOL_RANDOM_H
#define CARACOL_RANDOM_H

#include <stdint.h>

typedef struct {
    uint32_t state;
} GameRandom;

void random_seed(GameRandom *random, uint64_t seed);
uint32_t random_next(GameRandom *random);
int random_range(GameRandom *random, int minimum, int maximum);

#endif
