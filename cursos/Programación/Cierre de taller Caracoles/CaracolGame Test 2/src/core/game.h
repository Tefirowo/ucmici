#ifndef CARACOL_GAME_H
#define CARACOL_GAME_H

#include "../persistence/player.h"
#include "../race/race.h"

#include <stddef.h>

typedef enum {
    SCREEN_MENU,
    SCREEN_CUSTOM,
    SCREEN_BETTING,
    SCREEN_SETTINGS,
    SCREEN_CREDITS,
    SCREEN_RACE,
    SCREEN_PAUSED,
    SCREEN_ROUND_SUMMARY,
    SCREEN_RESULTS,
    SCREEN_PODIUM,
    SCREEN_DIPLOMA,
    SCREEN_EXIT
} GameScreen;

typedef enum {
    GAME_MODE_NORMAL,
    GAME_MODE_CUSTOM
} GameMode;

typedef enum {
    RACE_PHASE_ROLL,
    RACE_PHASE_REVEAL
} RacePhase;

typedef enum {
    SOUND_NONE,
    SOUND_CLICK,
    SOUND_ROLL,
    SOUND_REVEAL,
    SOUND_ROUND,
    SOUND_WIN,
    SOUND_LOSS,
    SOUND_CHEER
} GameSound;

typedef struct {
    GameScreen screen;
    GameScreen pausedScreen;
    GameMode mode;
    Race race;
    PlayerData player;
    char playerPath[256];
    char seedInput[SEED_TEXT_CAPACITY];
    size_t seedInputLength;
    char notice[128];
    int menuSelection;
    int customSelection;
    int selectedSnail;
    int selectedBetSnail;
    int64_t betAmount;
    int64_t betStake;
    int betPlaced;
    int betSettled;
    int betWon;
    int betRefunded;
    int activeParticipant;
    int rollValue;
    int rollPreviousDistance;
    int roundIndex;
    int customTrackLengthCm;
    RacePhase racePhase;
    float stateTimer;
    float phaseTimer;
    float noticeTimer;
    float animationSpeed;
    float visualProgress[SNAIL_COUNT];
    float totalTime;
    double raceStartedAt;
    double pauseStartedAt;
    double pausedDuration;
    double raceElapsedSeconds;
    unsigned soundSerial;
    GameSound soundEvent;
    int finalAnnounced;
    int betsEnabledAtLaunch;
} Game;

void game_init(Game *game);
void game_update(Game *game, float deltaTime);
void game_signal(Game *game, GameSound sound);
void game_start(Game *game, GameMode mode, uint64_t seed);
void game_persist(Game *game);
uint64_t game_make_automatic_seed(void);
const char *game_screen_name(GameScreen screen);

#endif
