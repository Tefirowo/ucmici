#include "game.h"

#include "../../config.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "raylib.h"

#define SAVE_PATH "saves/jugador.caracol"
#define BET_REWARD_MULTIPLIER 2
#define ROUND_PRESENTATION_SECONDS 3.5f

static void set_notice(Game *game, const char *message)
{
    snprintf(game->notice, sizeof game->notice, "%s", message);
    game->noticeTimer = 3.0f;
}

void game_signal(Game *game, GameSound sound)
{
    if (sound == SOUND_NONE) return;
    game->soundEvent = sound;
    ++game->soundSerial;
}

void game_persist(Game *game)
{
    if (!player_save(&game->player, game->playerPath)) {
        set_notice(game, "No se pudo guardar jugador.caracol");
        fprintf(stderr, "Error: no fue posible guardar %s\n", game->playerPath);
    }
}

void game_init(Game *game)
{
    PlayerLoadResult result;

    memset(game, 0, sizeof *game);
    snprintf(game->playerPath, sizeof game->playerPath, "%s", SAVE_PATH);
    player_defaults(&game->player);
    result = player_load(&game->player, game->playerPath);
    game->screen = SCREEN_MENU;
    game->animationSpeed = 1.0f;
    game->customTrackLengthCm = NORMAL_TRACK_LENGTH_CM;
    game->betAmount = 10;
    game->betsEnabledAtLaunch =
        game->player.betsUnlocked && !game->player.firstRun;

    if (result == PLAYER_LOAD_MISSING) {
        set_notice(game, "Nuevo cronometrista: las apuestas estan bloqueadas por esta primera partida.");
        game_persist(game);
    } else if (result == PLAYER_LOAD_CORRUPT) {
        player_defaults(&game->player);
        set_notice(game, "Archivo de jugador invalido; se usaran valores iniciales.");
        fprintf(stderr, "Aviso: %s contiene datos invalidos; se usaran valores iniciales.\n",
                game->playerPath);
    } else if (result == PLAYER_LOAD_ERROR) {
        set_notice(game, "No se pudo leer el archivo de jugador.");
        fprintf(stderr, "Error: no fue posible leer %s\n", game->playerPath);
    } else if (game->player.betsUnlocked) {
        set_notice(game, "Apuestas virtuales desbloqueadas.");
    }
}

uint64_t game_make_automatic_seed(void)
{
    time_t now = time(NULL);
    clock_t ticks = clock();
    struct tm *local = localtime(&now);
    uint64_t value = (uint64_t)now ^ ((uint64_t)(unsigned long)ticks << 32);

    if (local != NULL) {
        uint64_t date = (uint64_t)(local->tm_year + 1900);
        date = date * 100u + (uint64_t)(local->tm_mon + 1);
        date = date * 100u + (uint64_t)local->tm_mday;
        date = date * 100u + (uint64_t)local->tm_hour;
        date = date * 100u + (uint64_t)local->tm_min;
        date = date * 100u + (uint64_t)local->tm_sec;
        value ^= date * 0x9e3779b97f4a7c15ULL;
    }

    value += 0x9e3779b97f4a7c15ULL;
    value = (value ^ (value >> 30)) * 0xbf58476d1ce4e5b9ULL;
    value = (value ^ (value >> 27)) * 0x94d049bb133111ebULL;
    return value ^ (value >> 31);
}

const char *game_screen_name(GameScreen screen)
{
    static const char *const names[] = {
        "Menu principal", "Carrera personalizada", "Apuestas",
        "Configuracion", "Creditos", "Carrera", "Pausa",
        "Estado de ronda", "Resultados", "Podio", "Diploma", "Salida"
    };
    if ((unsigned)screen >= sizeof names / sizeof names[0]) return "Desconocido";
    return names[screen];
}

static void game_reset_bet(Game *game)
{
    game->betPlaced = 0;
    game->betSettled = 0;
    game->betWon = 0;
    game->betRefunded = 0;
    game->betStake = 0;
}

void game_start(Game *game, GameMode mode, uint64_t seed)
{
    int participant;
    int keepBet = game->betPlaced && !game->betSettled;

    game->mode = mode;
    game->customTrackLengthCm = mode == GAME_MODE_NORMAL
        ? NORMAL_TRACK_LENGTH_CM : game->customTrackLengthCm;
    race_init(&game->race, seed);
    game->activeParticipant = 0;
    game->roundIndex = 0;
    game->racePhase = RACE_PHASE_ROLL;
    game->phaseTimer = 0.0f;
    game->stateTimer = 0.0f;
    game->rollValue = 0;
    game->rollPreviousDistance = 0;
    game->finalAnnounced = 0;
    game->screen = SCREEN_RACE;
    game->raceStartedAt = GetTime();
    game->pauseStartedAt = 0.0;
    game->pausedDuration = 0.0;
    game->raceElapsedSeconds = 0.0;
    for (participant = 0; participant < SNAIL_COUNT; ++participant) {
        game->visualProgress[participant] = 0.0f;
    }
    if (!keepBet) game_reset_bet(game);

    printf("\nModo: %s | Semilla: %llu | Pista visual: %d cm\n",
           mode == GAME_MODE_NORMAL ? "normal" : "personalizado",
           (unsigned long long)seed, game->customTrackLengthCm);
    printf("La distancia de clasificacion siempre es la suma real de las 5 tiradas.\n");
    game_signal(game, SOUND_ROLL);
}

static int parse_seed(const char *text, uint64_t *seed)
{
    char *end;
    unsigned long long parsed;

    if (text[0] == '\0' || text[0] == '-') return 0;
    errno = 0;
    parsed = strtoull(text, &end, 10);
    if (errno == ERANGE || end == text || *end != '\0') return 0;
    *seed = (uint64_t)parsed;
    return 1;
}

static void settle_bet(Game *game)
{
    int tiedAtTop = 0;
    int position;

    if (!game->betPlaced || game->betSettled) return;

    for (position = 0; position < SNAIL_COUNT; ++position) {
        if (game->race.distances[position] == game->race.distances[0] &&
            game->race.timesMs[position] == game->race.timesMs[0]) {
            ++tiedAtTop;
        }
    }

    if (tiedAtTop > 1) {
        for (position = 0; position < tiedAtTop; ++position) {
            if (game->race.ids[position] == game->selectedBetSnail) {
                game->player.points += game->betStake;
                game->betRefunded = 1;
                game->player.lastBetOutcome = 2;
                break;
            }
        }
        if (!game->betRefunded) game->player.lastBetOutcome = -1;
    } else if (game->race.ids[0] == game->selectedBetSnail) {
        game->player.points += game->betStake * BET_REWARD_MULTIPLIER;
        game->player.lastBetOutcome = 1;
        game->betWon = 1;
        ++game->player.betsWon;
        game_signal(game, SOUND_WIN);
    } else {
        game->player.lastBetOutcome = -1;
        game_signal(game, SOUND_LOSS);
    }
    game->betSettled = 1;

    if (game->betWon) {
        set_notice(game, "Apuesta ganada: premio bruto de 2x el monto apostado.");
    } else if (game->betRefunded) {
        set_notice(game, "Empate en el primer puesto: apuesta reembolsada.");
    } else {
        set_notice(game, "Apuesta no acertada: se descuentan los puntos apostados.");
    }
}

static void finish_race(Game *game)
{
    int participant;
    double elapsed;
    uint32_t elapsedMilliseconds;

    if (game->finalAnnounced) return;
    elapsed = GetTime() - game->raceStartedAt - game->pausedDuration;
    if (elapsed < 0.0) elapsed = 0.0;
    if (elapsed > (double)UINT32_MAX / 1000.0) {
        elapsed = (double)UINT32_MAX / 1000.0;
    }
    elapsedMilliseconds = (uint32_t)(elapsed * 1000.0 + 0.5);
    game->raceElapsedSeconds = elapsed;
    for (participant = 0; participant < SNAIL_COUNT; ++participant) {
        game->race.timesMs[participant] = elapsedMilliseconds;
    }
    race_sort_bubble(&game->race);
    race_print_ranking(&game->race);

    ++game->player.gamesPlayed;
    game->player.firstRun = 0;
    game->player.betsUnlocked = 1;
    game->player.lastSeed = game->race.seed;
    game->player.lastWinner = race_has_unique_winner(&game->race)
        ? game->race.ids[0] : -1;
    game->player.lastDistance = game->race.distances[0];
    settle_bet(game);
    game->finalAnnounced = 1;
    game_persist(game);
    game->screen = SCREEN_RESULTS;
    game->stateTimer = 0.0f;
}

static void start_bet_race(Game *game)
{
    uint64_t seed = 0;

    if (!game->betsEnabledAtLaunch) {
        set_notice(game, "Las apuestas se habilitan despues de completar la primera carrera.");
        game->screen = SCREEN_MENU;
        return;
    }
    if (game->betAmount <= 0 || game->betAmount > game->player.points) {
        set_notice(game, "Monto invalido o saldo insuficiente.");
        return;
    }
    if (game->mode == GAME_MODE_CUSTOM &&
        !parse_seed(game->seedInput, &seed)) {
        set_notice(game, "Ingresa una semilla valida para la carrera personalizada.");
        return;
    }

    game->betStake = game->betAmount;
    game->player.points -= game->betStake;
    ++game->player.betsPlaced;
    game->player.lastBetAmount = game->betStake;
    game->player.lastBetOutcome = 0;
    game->selectedBetSnail = game->selectedSnail;
    game->player.lastBetChoice = game->selectedBetSnail;
    game->betPlaced = 1;
    game->betSettled = 0;
    game_persist(game);
    game_start(game, game->mode,
        game->mode == GAME_MODE_CUSTOM
            ? seed
            : game_make_automatic_seed());
}

static void advance_round(Game *game)
{
    if (game->race.roundsCompleted == ROUND_COUNT) {
        finish_race(game);
        return;
    }
    game->roundIndex = game->race.roundsCompleted;
    game->activeParticipant = 0;
    game->phaseTimer = 0.0f;
    game->racePhase = RACE_PHASE_ROLL;
    game->screen = SCREEN_RACE;
    game_signal(game, SOUND_ROLL);
}

static void update_race(Game *game, float dt)
{
    int participant;
    float scaledDelta = dt * game->animationSpeed;
    if (IsKeyDown(KEY_SPACE)) scaledDelta *= 2.0f;

    game->phaseTimer += scaledDelta;
    if (game->racePhase == RACE_PHASE_ROLL && game->phaseTimer >= 0.85f) {
        game->rollPreviousDistance =
            game->race.distances[game->activeParticipant];
        game->rollValue = race_roll(&game->race, game->roundIndex,
                                    game->activeParticipant);
        if (game->rollValue < 0) {
            fprintf(stderr, "Error interno: se intento repetir o desordenar una tirada.\n");
            game->screen = SCREEN_PAUSED;
            return;
        }
        game->racePhase = RACE_PHASE_REVEAL;
        game->phaseTimer = 0.0f;
        game_signal(game, SOUND_REVEAL);
    } else if (game->racePhase == RACE_PHASE_REVEAL &&
               game->phaseTimer >= 1.35f) {
        game->phaseTimer = 0.0f;
        ++game->activeParticipant;
        if (game->activeParticipant == SNAIL_COUNT) {
            race_print_round(&game->race, game->roundIndex);
            game->screen = SCREEN_ROUND_SUMMARY;
            game->stateTimer = 0.0f;
            game_signal(game, SOUND_ROUND);
        } else {
            game->racePhase = RACE_PHASE_ROLL;
            game_signal(game, SOUND_ROLL);
        }
    }

    for (participant = 0; participant < SNAIL_COUNT; ++participant) {
        float target = (float)game->race.distances[participant] /
                       (float)game->customTrackLengthCm;
        if (target > 1.0f) target = 1.0f;
        game->visualProgress[participant] +=
            (target - game->visualProgress[participant]) *
            (scaledDelta * 4.0f < 1.0f ? scaledDelta * 4.0f : 1.0f);
    }
}

static void update_menu(Game *game)
{
    Rectangle options[6] = {
        { GAME_WIDTH / 2.0f - 190, 310, 380, 58 },
        { GAME_WIDTH / 2.0f - 190, 374, 380, 58 },
        { GAME_WIDTH / 2.0f - 190, 438, 380, 58 },
        { GAME_WIDTH / 2.0f - 190, 502, 380, 58 },
        { GAME_WIDTH / 2.0f - 190, 566, 380, 58 },
        { GAME_WIDTH / 2.0f - 190, 630, 380, 58 }
    };
    Vector2 mouse = GetMousePosition();
    int index;
    mouse.x *= (float)GAME_WIDTH / (float)GetScreenWidth();
    mouse.y *= (float)GAME_HEIGHT / (float)GetScreenHeight();

    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
        game->menuSelection = (game->menuSelection + 1) % 6;
        game_signal(game, SOUND_CLICK);
    }
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) {
        game->menuSelection = (game->menuSelection + 5) % 6;
        game_signal(game, SOUND_CLICK);
    }
    for (index = 0; index < 6; ++index) {
        if (CheckCollisionPointRec(mouse, options[index])) {
            game->menuSelection = index;
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                game_signal(game, SOUND_CLICK);
                if (index == 0) game_start(game, GAME_MODE_NORMAL, game_make_automatic_seed());
                else if (index == 1) game->screen = SCREEN_CUSTOM;
                else if (index == 2 && game->betsEnabledAtLaunch) {
                    game->screen = SCREEN_BETTING;
                    game->betAmount = game->player.points < 10
                        ? game->player.points : 10;
                }
                else if (index == 3) game->screen = SCREEN_SETTINGS;
                else if (index == 4) game->screen = SCREEN_CREDITS;
                else if (index == 5) game->screen = SCREEN_EXIT;
            }
        }
    }

    if (IsKeyPressed(KEY_ENTER)) {
        game_signal(game, SOUND_CLICK);
        if (game->menuSelection == 0) {
            game_start(game, GAME_MODE_NORMAL, game_make_automatic_seed());
        } else if (game->menuSelection == 1) {
            game->screen = SCREEN_CUSTOM;
        } else if (game->menuSelection == 2 && game->betsEnabledAtLaunch) {
            game->screen = SCREEN_BETTING;
            game->betAmount = game->player.points < 10
                ? game->player.points : 10;
        } else if (game->menuSelection == 2) {
            set_notice(game, "Completa una carrera para desbloquear las apuestas virtuales.");
        } else if (game->menuSelection == 3) {
            game->screen = SCREEN_SETTINGS;
        } else if (game->menuSelection == 4) {
            game->screen = SCREEN_CREDITS;
        } else {
            game->screen = SCREEN_EXIT;
        }
    }
}

static void update_custom(Game *game)
{
    int character;

    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_DOWN)) {
        game->customSelection = 1 - game->customSelection;
    }
    if (game->customSelection == 0) {
        if (IsKeyPressed(KEY_LEFT) && game->customTrackLengthCm > 50)
            game->customTrackLengthCm -= 10;
        if (IsKeyPressed(KEY_RIGHT) && game->customTrackLengthCm < 300)
            game->customTrackLengthCm += 10;
    } else {
        if (IsKeyPressed(KEY_BACKSPACE) && game->seedInputLength > 0) {
            game->seedInput[--game->seedInputLength] = '\0';
        }
        character = GetCharPressed();
        while (character > 0) {
            if (character >= '0' && character <= '9' &&
                game->seedInputLength + 1 < sizeof game->seedInput) {
                game->seedInput[game->seedInputLength++] = (char)character;
                game->seedInput[game->seedInputLength] = '\0';
            }
            character = GetCharPressed();
        }
    }
    if (IsKeyPressed(KEY_ENTER)) {
        uint64_t seed;
        if (!parse_seed(game->seedInput, &seed)) {
            set_notice(game, "La semilla debe ser un entero decimal entre 0 y 2^64-1.");
        } else {
            game->mode = GAME_MODE_CUSTOM;
            game_start(game, GAME_MODE_CUSTOM, seed);
        }
    }
}

static void update_betting(Game *game)
{
    if (IsKeyPressed(KEY_UP)) game->selectedSnail =
        (game->selectedSnail + SNAIL_COUNT - 1) % SNAIL_COUNT;
    if (IsKeyPressed(KEY_DOWN)) game->selectedSnail =
        (game->selectedSnail + 1) % SNAIL_COUNT;
    if (IsKeyPressed(KEY_LEFT) && game->betAmount > 1) {
        game->betAmount -= 10;
        if (game->betAmount < 1) game->betAmount = 1;
    }
    if (IsKeyPressed(KEY_RIGHT) && game->betAmount < game->player.points) {
        game->betAmount += 10;
        if (game->betAmount > game->player.points) {
            game->betAmount = game->player.points;
        }
    }
    if (IsKeyPressed(KEY_TAB)) {
        game->mode = game->mode == GAME_MODE_NORMAL
            ? GAME_MODE_CUSTOM : GAME_MODE_NORMAL;
        if (game->mode == GAME_MODE_CUSTOM && game->seedInput[0] == '\0') {
            snprintf(game->seedInput, sizeof game->seedInput, "%llu",
                     (unsigned long long)game_make_automatic_seed());
            game->seedInputLength = strlen(game->seedInput);
        }
    }
    if (game->mode == GAME_MODE_CUSTOM) {
        int character;
        if (IsKeyPressed(KEY_BACKSPACE) && game->seedInputLength > 0) {
            game->seedInput[--game->seedInputLength] = '\0';
        }
        character = GetCharPressed();
        while (character > 0) {
            if (character >= '0' && character <= '9' &&
                game->seedInputLength + 1 < sizeof game->seedInput) {
                game->seedInput[game->seedInputLength++] = (char)character;
                game->seedInput[game->seedInputLength] = '\0';
            }
            character = GetCharPressed();
        }
    }
    if (IsKeyPressed(KEY_ENTER)) start_bet_race(game);
}

static void adjust_volume(float *volume, float direction)
{
    *volume += direction * 0.05f;
    if (*volume < 0.0f) *volume = 0.0f;
    if (*volume > 1.0f) *volume = 1.0f;
}

static void update_settings(Game *game)
{
    if (IsKeyPressed(KEY_UP)) game->customSelection =
        (game->customSelection + 3) % 4;
    if (IsKeyPressed(KEY_DOWN)) game->customSelection =
        (game->customSelection + 1) % 4;
    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_RIGHT)) {
        float direction = IsKeyPressed(KEY_RIGHT) ? 1.0f : -1.0f;
        if (game->customSelection == 0) adjust_volume(&game->player.musicVolume, direction);
        else if (game->customSelection == 1) adjust_volume(&game->player.effectsVolume, direction);
        else if (game->customSelection == 2) adjust_volume(&game->player.crowdVolume, direction);
        else {
            game->animationSpeed += direction * 0.1f;
            if (game->animationSpeed < 0.5f) game->animationSpeed = 0.5f;
            if (game->animationSpeed > 2.0f) game->animationSpeed = 2.0f;
        }
    }
    if (IsKeyPressed(KEY_F)) {
        ToggleFullscreen();
    }
    if (IsKeyPressed(KEY_R)) {
        int width = GetScreenWidth();
        int height = GetScreenHeight();
        if (width < 1400) SetWindowSize(1440, 900);
        else if (height < 1000) SetWindowSize(1920, 1080);
        else SetWindowSize(1280, 720);
    }
}

void game_update(Game *game, float deltaTime)
{
    int participant;
    float dt = deltaTime;

    if (dt < 0.0f) dt = 0.0f;
    if (dt > 0.05f) dt = 0.05f;
    game->soundEvent = SOUND_NONE;
    game->totalTime += dt;
    if (game->noticeTimer > 0.0f) game->noticeTimer -= dt;

    if (IsKeyPressed(KEY_ESCAPE)) {
        if (game->screen == SCREEN_MENU) {
            game->screen = SCREEN_EXIT;
        } else if (game->screen == SCREEN_RACE ||
                   game->screen == SCREEN_ROUND_SUMMARY) {
            game->pausedScreen = game->screen;
            game->pauseStartedAt = GetTime();
            game->screen = SCREEN_PAUSED;
        } else if (game->screen == SCREEN_PAUSED) {
            game->pausedDuration += GetTime() - game->pauseStartedAt;
            game->screen = game->pausedScreen;
        } else {
            game->screen = SCREEN_MENU;
            game_persist(game);
        }
    }

    if (game->screen == SCREEN_PAUSED) {
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_P)) {
            game->pausedDuration += GetTime() - game->pauseStartedAt;
            game->screen = game->pausedScreen;
        }
        return;
    }
    if ((game->screen == SCREEN_RACE ||
         game->screen == SCREEN_ROUND_SUMMARY) && IsKeyPressed(KEY_P)) {
        game->pausedScreen = game->screen;
        game->pauseStartedAt = GetTime();
        game->screen = SCREEN_PAUSED;
        return;
    }

    if (game->screen == SCREEN_RACE ||
        game->screen == SCREEN_ROUND_SUMMARY) {
        game->raceElapsedSeconds = GetTime() - game->raceStartedAt -
                                   game->pausedDuration;
        if (game->raceElapsedSeconds < 0.0) game->raceElapsedSeconds = 0.0;
    }

    switch (game->screen) {
        case SCREEN_MENU:
            update_menu(game);
            break;
        case SCREEN_CUSTOM:
            update_custom(game);
            break;
        case SCREEN_BETTING:
            update_betting(game);
            break;
        case SCREEN_SETTINGS:
            update_settings(game);
            if (IsKeyPressed(KEY_ENTER)) {
                game_persist(game);
                game->screen = SCREEN_MENU;
            }
            break;
        case SCREEN_CREDITS:
            if (IsKeyPressed(KEY_ENTER)) game->screen = SCREEN_MENU;
            break;
        case SCREEN_RACE:
            if (IsKeyPressed(KEY_UP)) {
                game->animationSpeed += 0.1f;
                if (game->animationSpeed > 2.0f) game->animationSpeed = 2.0f;
            }
            if (IsKeyPressed(KEY_DOWN)) {
                game->animationSpeed -= 0.1f;
                if (game->animationSpeed < 0.5f) game->animationSpeed = 0.5f;
            }
            update_race(game, dt);
            break;
        case SCREEN_ROUND_SUMMARY:
            game->stateTimer += dt * game->animationSpeed;
            if (IsKeyPressed(KEY_ENTER) ||
                game->stateTimer >= ROUND_PRESENTATION_SECONDS) {
                advance_round(game);
            }
            break;
        case SCREEN_RESULTS:
            game->stateTimer += dt;
            if (IsKeyPressed(KEY_C)) {
                SetClipboardText(TextFormat("%llu",
                    (unsigned long long)game->race.seed));
                set_notice(game, "Semilla copiada al portapapeles.");
            }
            if (IsKeyPressed(KEY_ENTER)) {
                game->screen = SCREEN_PODIUM;
                game->stateTimer = 0.0f;
                game_signal(game, SOUND_CHEER);
            }
            break;
        case SCREEN_PODIUM:
            game->stateTimer += dt;
            if (game->stateTimer > 9.0f || IsKeyPressed(KEY_ENTER)) {
                game->screen = SCREEN_DIPLOMA;
                game->stateTimer = 0.0f;
            }
            break;
        case SCREEN_DIPLOMA:
            game->stateTimer += dt;
            if (IsKeyPressed(KEY_ENTER)) {
                game->screen = SCREEN_MENU;
                game_persist(game);
            }
            break;
        case SCREEN_EXIT:
            break;
        case SCREEN_PAUSED:
            break;
    }

    for (participant = 0; participant < SNAIL_COUNT; ++participant) {
        if (game->visualProgress[participant] < 0.0f) {
            game->visualProgress[participant] = 0.0f;
        }
    }
}
