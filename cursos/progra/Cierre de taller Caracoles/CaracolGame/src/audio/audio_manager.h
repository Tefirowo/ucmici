#ifndef AUDIO_AUDIO_MANAGER_H
#define AUDIO_AUDIO_MANAGER_H

#include "raylib.h"

typedef enum {
    MUSIC_MENU = 0,
    MUSIC_PRESENTATION,
    MUSIC_RACE,
    MUSIC_POST_RACE,
    MUSIC_COUNT
} GameMusic;

typedef enum {
    SFX_COUNTDOWN = 0,
    SFX_START_SHOT,
    SFX_DRUMROLL,
    SFX_THIRD_PLACE,
    SFX_SECOND_PLACE,
    SFX_FIRST_PLACE,
    SFX_APPLAUSE,
    SFX_CROWD_OOOH,
    SFX_DIPLOMA,
    SFX_CLICK,
    SFX_COUNT
} GameSfx;

typedef struct {
    Music music[MUSIC_COUNT];
    Sound sfx[SFX_COUNT];
    unsigned char music_loaded[MUSIC_COUNT];
    unsigned char sfx_loaded[SFX_COUNT];
    int current_music;
    int audio_ready;
} AudioManager;

void audio_manager_init(AudioManager *audio);
void audio_manager_update(AudioManager *audio);
void audio_manager_set_music(AudioManager *audio, GameMusic music, int looped);
void audio_manager_stop_music(AudioManager *audio);
void audio_manager_play_sfx(AudioManager *audio, GameSfx sfx);
void audio_manager_unload(AudioManager *audio);
const char *audio_manager_sfx_name(GameSfx sfx);

#endif
