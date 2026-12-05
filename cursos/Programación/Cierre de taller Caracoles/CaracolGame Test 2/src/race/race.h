#ifndef CARACOL_RACE_H
#define CARACOL_RACE_H

#include "../../config.h"
#include "../core/random.h"

#include <stdint.h>

typedef struct {
    char names[SNAIL_COUNT][NAME_CAPACITY];
    int distances[SNAIL_COUNT];
    uint32_t timesMs[SNAIL_COUNT];
    int ids[SNAIL_COUNT];
    int advances[ROUND_COUNT][SNAIL_COUNT];
    int roundsCompleted;
    int rollsInRound;
    uint64_t seed;
    GameRandom random;
} Race;

void race_init(Race *race, uint64_t seed);
int race_roll(Race *race, int roundIndex, int participantIndex);
void race_sort_bubble(Race *race);
int race_has_unique_winner(const Race *race);
int race_rank_for_position(const Race *race, int position);
void race_print_round(const Race *race, int roundIndex);
void race_print_ranking(const Race *race);

#endif
