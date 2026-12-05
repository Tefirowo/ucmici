#include "race.h"

#include <stdio.h>
#include <string.h>

static const char *const participantNames[SNAIL_COUNT] = {
    "Turbo", "Rayo", "Chispa", "Bombón", "Relámpago"
};

static int participant_precedes(const Race *race, int left, int right)
{
    if (race->distances[left] != race->distances[right]) {
        return race->distances[left] > race->distances[right];
    }
    return race->timesMs[left] < race->timesMs[right];
}

static void swap_participants(Race *race, int left, int right)
{
    char name[NAME_CAPACITY];
    int distance;
    uint32_t timeMs;
    int id;

    memcpy(name, race->names[left], sizeof name);
    memcpy(race->names[left], race->names[right], sizeof race->names[left]);
    memcpy(race->names[right], name, sizeof race->names[right]);

    distance = race->distances[left];
    race->distances[left] = race->distances[right];
    race->distances[right] = distance;

    timeMs = race->timesMs[left];
    race->timesMs[left] = race->timesMs[right];
    race->timesMs[right] = timeMs;

    id = race->ids[left];
    race->ids[left] = race->ids[right];
    race->ids[right] = id;
}

void race_init(Race *race, uint64_t seed)
{
    int participant;

    memset(race, 0, sizeof *race);
    race->seed = seed;
    random_seed(&race->random, seed);
    for (participant = 0; participant < SNAIL_COUNT; ++participant) {
        snprintf(race->names[participant], NAME_CAPACITY, "%s",
                 participantNames[participant]);
        race->ids[participant] = participant;
    }
}

int race_roll(Race *race, int roundIndex, int participantIndex)
{
    int advance;

    if (roundIndex != race->roundsCompleted ||
        participantIndex != race->rollsInRound ||
        roundIndex < 0 || roundIndex >= ROUND_COUNT ||
        participantIndex < 0 || participantIndex >= SNAIL_COUNT) {
        return -1;
    }

    advance = random_range(&race->random, MIN_ADVANCE_CM, MAX_ADVANCE_CM);
    race->advances[roundIndex][participantIndex] = advance;
    race->distances[participantIndex] += advance;

    ++race->rollsInRound;
    if (race->rollsInRound == SNAIL_COUNT) {
        race->rollsInRound = 0;
        ++race->roundsCompleted;
    }
    return advance;
}

void race_sort_bubble(Race *race)
{
    int pass;

    for (pass = 0; pass < SNAIL_COUNT - 1; ++pass) {
        int index;
        int swapped = 0;

        for (index = 0; index < SNAIL_COUNT - 1 - pass; ++index) {
            if (participant_precedes(race, index + 1, index)) {
                swap_participants(race, index, index + 1);
                swapped = 1;
            }
        }
        if (!swapped) break;
    }
}

int race_has_unique_winner(const Race *race)
{
    return SNAIL_COUNT < 2 ||
        race->distances[0] != race->distances[1] ||
        race->timesMs[0] != race->timesMs[1];
}

int race_rank_for_position(const Race *race, int position)
{
    int rank;

    if (position < 0 || position >= SNAIL_COUNT) return 0;
    rank = position + 1;
    while (position > 0 &&
           race->distances[position] == race->distances[position - 1] &&
           race->timesMs[position] == race->timesMs[position - 1]) {
        --position;
        rank = position + 1;
    }
    return rank;
}

void race_print_round(const Race *race, int roundIndex)
{
    int participant;

    if (roundIndex < 0 || roundIndex >= ROUND_COUNT) return;
    printf("\n--- Estado de la ronda %d ---\n", roundIndex + 1);
    for (participant = 0; participant < SNAIL_COUNT; ++participant) {
        printf("%-12s: %d cm\n", race->names[participant],
               race->distances[participant]);
    }
    fflush(stdout);
}

void race_print_ranking(const Race *race)
{
    int position;
    printf("\n=== Ranking final (semilla %llu) ===\n",
           (unsigned long long)race->seed);
    printf("Posicion | Nombre      | Distancia | Tiempo\n");
    for (position = 0; position < SNAIL_COUNT; ++position) {
        const char *suffix = "";
        int tied = position > 0 &&
            race->distances[position] == race->distances[position - 1] &&
            race->timesMs[position] == race->timesMs[position - 1];
        if (tied) {
            suffix = " (empate)";
        }
        if (position == 0 && race_has_unique_winner(race)) suffix = " (ganador)";
        printf("%8d | %-11s | %6d cm | %u.%03u s%s\n",
               race_rank_for_position(race, position),
               race->names[position], race->distances[position],
               race->timesMs[position] / 1000u,
               race->timesMs[position] % 1000u,
               suffix);
    }
    fflush(stdout);
}
