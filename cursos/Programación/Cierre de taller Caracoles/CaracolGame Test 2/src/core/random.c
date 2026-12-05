#include "random.h"

#include <limits.h>

void random_seed(GameRandom *random, uint64_t seed)
{
    random->state = (uint32_t)(seed ^ (seed >> 32));
}

uint32_t random_next(GameRandom *random)
{
    random->state = random->state * 1664525u + 1013904223u;
    return random->state;
}

int random_range(GameRandom *random, int minimum, int maximum)
{
    uint32_t bound;
    uint32_t threshold;
    uint32_t value;

    if (maximum < minimum) return minimum;
    bound = (uint32_t)(maximum - minimum) + 1u;
    threshold = (uint32_t)(-bound) % bound;
    do {
        value = random_next(random);
    } while (value < threshold);

    return minimum + (int)(value % bound);
}
