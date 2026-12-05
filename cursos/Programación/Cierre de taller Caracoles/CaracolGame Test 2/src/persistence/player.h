#ifndef CARACOL_PLAYER_H
#define CARACOL_PLAYER_H

#include <stdint.h>

typedef struct {
    char name[32];
    int64_t points;
    int firstRun;
    int betsUnlocked;
    uint32_t gamesPlayed;
    uint64_t lastSeed;
    int lastWinner;
    int lastDistance;
    uint32_t betsPlaced;
    uint32_t betsWon;
    int64_t lastBetAmount;
    int lastBetChoice;
    int lastBetOutcome;
    float musicVolume;
    float effectsVolume;
    float crowdVolume;
} PlayerData;

typedef enum {
    PLAYER_LOAD_OK,
    PLAYER_LOAD_MISSING,
    PLAYER_LOAD_CORRUPT,
    PLAYER_LOAD_ERROR
} PlayerLoadResult;

void player_defaults(PlayerData *player);
PlayerLoadResult player_load(PlayerData *player, const char *path);
int player_save(const PlayerData *player, const char *path);

#endif
