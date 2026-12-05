#include "../src/persistence/player.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

#define TEST_PATH "tests/player_test_data.caracol"

int main(void)
{
    PlayerData player;
    PlayerData loaded;
    FILE *file;

    remove(TEST_PATH);
    player_defaults(&player);
    assert(player_load(&loaded, TEST_PATH) == PLAYER_LOAD_MISSING);

    player.points = 245;
    player.gamesPlayed = 3;
    player.lastSeed = 1234567890123ULL;
    player.betsUnlocked = 1;
    player.firstRun = 0;
    player.lastBetChoice = 3;
    player.lastBetAmount = 20;
    player.lastBetOutcome = 1;
    player.musicVolume = 0.25f;
    assert(player_save(&player, TEST_PATH));
    player_defaults(&loaded);
    assert(player_load(&loaded, TEST_PATH) == PLAYER_LOAD_OK);
    assert(loaded.points == 245);
    assert(loaded.gamesPlayed == 3);
    assert(loaded.lastSeed == 1234567890123ULL);
    assert(loaded.betsUnlocked == 1);
    assert(loaded.firstRun == 0);
    assert(loaded.lastBetChoice == 3);
    assert(loaded.lastBetAmount == 20);
    assert(loaded.lastBetOutcome == 1);
    assert(loaded.musicVolume > 0.24f && loaded.musicVolume < 0.26f);

    file = fopen(TEST_PATH, "w");
    assert(file != NULL);
    fputs("format=1\nname=Cronometrador\npoints=100\nfirstRun=0\n"
          "betsUnlocked=1\ngamesPlayed=1\nlastSeed=7\nlastWinner=0\n"
          "lastDistance=30\nbetsPlaced=0\nbetsWon=0\nlastBetAmount=0\n"
          "lastBetOutcome=-1\nmusicVolume=0.650\neffectsVolume=0.800\n"
          "crowdVolume=0.550\n", file);
    assert(fclose(file) == 0);
    assert(player_load(&loaded, TEST_PATH) == PLAYER_LOAD_OK);
    assert(loaded.lastBetChoice == -1);

    file = fopen(TEST_PATH, "w");
    assert(file != NULL);
    fputs("format=1\npoints=not-a-number\n", file);
    assert(fclose(file) == 0);
    assert(player_load(&loaded, TEST_PATH) == PLAYER_LOAD_CORRUPT);
    remove(TEST_PATH);

    puts("player tests: ok");
    return 0;
}
