#include "../src/race/race.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_five_rounds_and_accumulation(void)
{
    Race first;
    Race replay;
    int totals[SNAIL_COUNT] = { 0 };
    int round;
    int participant;

    race_init(&first, 8675309u);
    race_init(&replay, 8675309u);
    assert(strcmp(first.names[0], "Turbo") == 0);
    assert(strcmp(first.names[4], "Relámpago") == 0);
    assert(first.roundsCompleted == 0);
    assert(race_roll(&first, 0, 1) == -1);

    for (round = 0; round < ROUND_COUNT; ++round) {
        for (participant = 0; participant < SNAIL_COUNT; ++participant) {
            int advance = race_roll(&first, round, participant);
            int replayAdvance = race_roll(&replay, round, participant);
            assert(advance >= MIN_ADVANCE_CM && advance <= MAX_ADVANCE_CM);
            assert(advance == replayAdvance);
            totals[participant] += advance;
            assert(first.distances[participant] == totals[participant]);
        }
        assert(first.roundsCompleted == round + 1);
    }

    assert(first.roundsCompleted == ROUND_COUNT);
    assert(first.rollsInRound == 0);
    assert(race_roll(&first, ROUND_COUNT - 1, SNAIL_COUNT - 1) == -1);
    for (participant = 0; participant < SNAIL_COUNT; ++participant) {
        assert(first.distances[participant] >= ROUND_COUNT);
        assert(first.distances[participant] <= ROUND_COUNT * MAX_ADVANCE_CM);
        assert(first.timesMs[participant] == 0u);
    }
}

static void test_bubble_sort_keeps_parallel_data_and_breaks_ties(void)
{
    Race race;

    race_init(&race, 1u);
    race.distances[0] = 25;
    race.distances[1] = 21;
    race.distances[2] = 21;
    race.distances[3] = 40;
    race.distances[4] = 25;
    race.timesMs[0] = 5000;
    race.timesMs[1] = 3000;
    race.timesMs[2] = 2000;
    race.timesMs[3] = 4000;
    race.timesMs[4] = 1000;

    race_sort_bubble(&race);
    assert(race.ids[0] == 3 && race.distances[0] == 40);
    assert(race.ids[1] == 4 && race.distances[1] == 25 &&
           race.timesMs[1] == 1000);
    assert(race.ids[2] == 0 && race.distances[2] == 25 &&
           race.timesMs[2] == 5000);
    assert(race.ids[3] == 2 && race.distances[3] == 21 &&
           race.timesMs[3] == 2000);
    assert(race.ids[4] == 1 && race.distances[4] == 21 &&
           race.timesMs[4] == 3000);
    assert(strcmp(race.names[1], "Relámpago") == 0);
    assert(strcmp(race.names[4], "Rayo") == 0);
    assert(race_has_unique_winner(&race));
}

static void test_exact_ties_are_stable(void)
{
    Race race;

    race_init(&race, 2u);
    race.distances[0] = 20;
    race.distances[1] = 20;
    race.distances[2] = 10;
    race.distances[3] = 10;
    race.distances[4] = 5;
    race.timesMs[0] = 1000;
    race.timesMs[1] = 1000;
    race.timesMs[2] = 2000;
    race.timesMs[3] = 2000;
    race.timesMs[4] = 1000;

    race_sort_bubble(&race);
    assert(race.ids[0] == 0);
    assert(race.ids[1] == 1);
    assert(race.ids[2] == 2);
    assert(race.ids[3] == 3);
    assert(race.ids[4] == 4);
    assert(race_rank_for_position(&race, 0) == 1);
    assert(race_rank_for_position(&race, 1) == 1);
    assert(race_rank_for_position(&race, 2) == 3);
    assert(race_rank_for_position(&race, 3) == 3);
    assert(race_rank_for_position(&race, 4) == 5);
    assert(!race_has_unique_winner(&race));
}

int main(void)
{
    test_five_rounds_and_accumulation();
    test_bubble_sort_keeps_parallel_data_and_breaks_ties();
    test_exact_ties_are_stable();
    puts("race tests: ok");
    return 0;
}
