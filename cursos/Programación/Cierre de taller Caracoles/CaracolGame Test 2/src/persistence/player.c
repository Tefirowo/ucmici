#include "player.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#else
#include <sys/stat.h>
#endif

enum {
    FIELD_NAME = 1u << 0,
    FIELD_POINTS = 1u << 1,
    FIELD_FIRST_RUN = 1u << 2,
    FIELD_BETS_UNLOCKED = 1u << 3,
    FIELD_GAMES = 1u << 4,
    FIELD_LAST_SEED = 1u << 5,
    FIELD_LAST_WINNER = 1u << 6,
    FIELD_LAST_DISTANCE = 1u << 7,
    FIELD_BETS_PLACED = 1u << 8,
    FIELD_BETS_WON = 1u << 9,
    FIELD_LAST_BET_AMOUNT = 1u << 10,
    FIELD_LAST_BET_OUTCOME = 1u << 11,
    FIELD_MUSIC = 1u << 12,
    FIELD_EFFECTS = 1u << 13,
    FIELD_CROWD = 1u << 14,
    FIELD_VERSION = 1u << 15,
    FIELD_LAST_BET_CHOICE = 1u << 16,
    ALL_FIELDS = (1u << 17) - 1u,
    REQUIRED_FIELDS = ALL_FIELDS & ~FIELD_LAST_BET_CHOICE
};

static int parse_signed(const char *text, long long minimum, long long maximum,
                        long long *value)
{
    char *end;
    long long parsed;

    errno = 0;
    parsed = strtoll(text, &end, 10);
    if (errno == ERANGE || end == text || *end != '\0' ||
        parsed < minimum || parsed > maximum) return 0;
    *value = parsed;
    return 1;
}

static int parse_unsigned(const char *text, unsigned long long maximum,
                          unsigned long long *value)
{
    char *end;
    unsigned long long parsed;

    if (*text == '-') return 0;
    errno = 0;
    parsed = strtoull(text, &end, 10);
    if (errno == ERANGE || end == text || *end != '\0' ||
        parsed > maximum) return 0;
    *value = parsed;
    return 1;
}

static int parse_volume(const char *text, float *value)
{
    char *end;
    float parsed;

    errno = 0;
    parsed = strtof(text, &end);
    if (errno == ERANGE || end == text || *end != '\0' ||
        parsed < 0.0f || parsed > 1.0f) return 0;
    *value = parsed;
    return 1;
}

static int load_field(PlayerData *player, const char *key, const char *value,
                      unsigned *fields)
{
    long long signedValue;
    unsigned long long unsignedValue;

#define READ_SIGNED(field, bit, low, high, type) \
    if (strcmp(key, #field) == 0) { \
        if (!parse_signed(value, (low), (high), &signedValue)) return 0; \
        player->field = (type)signedValue; *fields |= (bit); return 1; \
    }
#define READ_UNSIGNED(field, bit, high, type) \
    if (strcmp(key, #field) == 0) { \
        if (!parse_unsigned(value, (high), &unsignedValue)) return 0; \
        player->field = (type)unsignedValue; *fields |= (bit); return 1; \
    }

    if (strcmp(key, "format") == 0) {
        if (!parse_signed(value, 1, 1, &signedValue)) return 0;
        *fields |= FIELD_VERSION;
        return 1;
    }
    if (strcmp(key, "name") == 0) {
        size_t length = strlen(value);
        if (length == 0 || length >= sizeof player->name) return 0;
        memcpy(player->name, value, length + 1);
        *fields |= FIELD_NAME;
        return 1;
    }
    READ_SIGNED(points, FIELD_POINTS, 0, 1000000000LL, int64_t)
    READ_SIGNED(firstRun, FIELD_FIRST_RUN, 0, 1, int)
    READ_SIGNED(betsUnlocked, FIELD_BETS_UNLOCKED, 0, 1, int)
    READ_UNSIGNED(gamesPlayed, FIELD_GAMES, UINT32_MAX, uint32_t)
    if (strcmp(key, "lastSeed") == 0) {
        if (!parse_unsigned(value, UINT64_MAX, &unsignedValue)) return 0;
        player->lastSeed = (uint64_t)unsignedValue;
        *fields |= FIELD_LAST_SEED;
        return 1;
    }
    READ_SIGNED(lastWinner, FIELD_LAST_WINNER, -1, 4, int)
    READ_SIGNED(lastDistance, FIELD_LAST_DISTANCE, 0, 50, int)
    READ_UNSIGNED(betsPlaced, FIELD_BETS_PLACED, UINT32_MAX, uint32_t)
    READ_UNSIGNED(betsWon, FIELD_BETS_WON, UINT32_MAX, uint32_t)
    READ_SIGNED(lastBetAmount, FIELD_LAST_BET_AMOUNT, 0, 1000000000LL, int64_t)
    READ_SIGNED(lastBetChoice, FIELD_LAST_BET_CHOICE, -1, 4, int)
    READ_SIGNED(lastBetOutcome, FIELD_LAST_BET_OUTCOME, -1, 2, int)
    if (strcmp(key, "musicVolume") == 0) {
        if (!parse_volume(value, &player->musicVolume)) return 0;
        *fields |= FIELD_MUSIC;
        return 1;
    }
    if (strcmp(key, "effectsVolume") == 0) {
        if (!parse_volume(value, &player->effectsVolume)) return 0;
        *fields |= FIELD_EFFECTS;
        return 1;
    }
    if (strcmp(key, "crowdVolume") == 0) {
        if (!parse_volume(value, &player->crowdVolume)) return 0;
        *fields |= FIELD_CROWD;
        return 1;
    }
    return 0;

#undef READ_SIGNED
#undef READ_UNSIGNED
}

static int create_parent_directory(const char *path)
{
    char directory[512];
    char *lastSlash;
    size_t length = strlen(path);

    if (length >= sizeof directory) return 0;
    memcpy(directory, path, length + 1);
    lastSlash = strrchr(directory, '/');
    {
        char *backslash = strrchr(directory, '\\');
        if (backslash != NULL && (lastSlash == NULL || backslash > lastSlash)) {
            lastSlash = backslash;
        }
    }
    if (lastSlash == NULL) return 1;
    *lastSlash = '\0';
    if (directory[0] == '\0') return 1;
#ifdef _WIN32
    if (_mkdir(directory) == 0 || errno == EEXIST) return 1;
#else
    if (mkdir(directory, 0755) == 0 || errno == EEXIST) return 1;
#endif
    return 0;
}

void player_defaults(PlayerData *player)
{
    memset(player, 0, sizeof *player);
    snprintf(player->name, sizeof player->name, "Cronometrador");
    player->points = 100;
    player->firstRun = 1;
    player->betsUnlocked = 0;
    player->lastWinner = -1;
    player->lastBetChoice = -1;
    player->musicVolume = 0.65f;
    player->effectsVolume = 0.8f;
    player->crowdVolume = 0.55f;
}

PlayerLoadResult player_load(PlayerData *player, const char *path)
{
    FILE *file;
    char line[256];
    unsigned fields = 0;
    PlayerData loaded;

    player_defaults(&loaded);
    file = fopen(path, "r");
    if (file == NULL) {
        return errno == ENOENT ? PLAYER_LOAD_MISSING : PLAYER_LOAD_ERROR;
    }

    while (fgets(line, sizeof line, file) != NULL) {
        char *separator;
        char *newline;

        newline = strpbrk(line, "\r\n");
        if (newline != NULL) *newline = '\0';
        if (line[0] == '\0' || line[0] == '#') continue;
        separator = strchr(line, '=');
        if (separator == NULL || separator == line || separator[1] == '\0') {
            fclose(file);
            return PLAYER_LOAD_CORRUPT;
        }
        *separator++ = '\0';
        if (!load_field(&loaded, line, separator, &fields)) {
            fclose(file);
            return PLAYER_LOAD_CORRUPT;
        }
    }
    if (ferror(file)) {
        fclose(file);
        return PLAYER_LOAD_ERROR;
    }
    fclose(file);

    if ((fields & REQUIRED_FIELDS) != REQUIRED_FIELDS ||
        loaded.betsWon > loaded.betsPlaced ||
        (loaded.betsUnlocked && loaded.firstRun)) {
        return PLAYER_LOAD_CORRUPT;
    }
    *player = loaded;
    return PLAYER_LOAD_OK;
}

int player_save(const PlayerData *player, const char *path)
{
    char temporary[600];
    FILE *file;
    int ok;

    if (!create_parent_directory(path) ||
        snprintf(temporary, sizeof temporary, "%s.tmp", path) >=
            (int)sizeof temporary) return 0;

    file = fopen(temporary, "w");
    if (file == NULL) return 0;
    ok = fprintf(file,
        "format=1\nname=%s\npoints=%lld\nfirstRun=%d\nbetsUnlocked=%d\n"
        "gamesPlayed=%u\nlastSeed=%llu\nlastWinner=%d\nlastDistance=%d\n"
        "betsPlaced=%u\nbetsWon=%u\nlastBetAmount=%lld\nlastBetChoice=%d\n"
        "lastBetOutcome=%d\n"
        "musicVolume=%.3f\neffectsVolume=%.3f\ncrowdVolume=%.3f\n",
        player->name, (long long)player->points, player->firstRun,
        player->betsUnlocked, (unsigned)player->gamesPlayed,
        (unsigned long long)player->lastSeed, player->lastWinner,
        player->lastDistance, (unsigned)player->betsPlaced,
        (unsigned)player->betsWon, (long long)player->lastBetAmount,
        player->lastBetChoice, player->lastBetOutcome,
        (double)player->musicVolume,
        (double)player->effectsVolume, (double)player->crowdVolume) >= 0;
    if (fclose(file) != 0) ok = 0;
    if (!ok) {
        remove(temporary);
        return 0;
    }

#ifdef _WIN32
    if (!MoveFileExA(temporary, path,
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        remove(temporary);
        return 0;
    }
#else
    if (rename(temporary, path) != 0) {
        remove(temporary);
        return 0;
    }
#endif
    return 1;
}
