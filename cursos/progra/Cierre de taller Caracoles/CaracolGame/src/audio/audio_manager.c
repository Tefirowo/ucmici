#include "audio/audio_manager.h"
#include "core/assets.h"

#include <string.h>

static const char *MUSIC_FILES[MUSIC_COUNT] = {
    "sonidos/musica_menu.wav",
    "sonidos/musica_presentacion.wav",
    "sonidos/musica_carrera.wav",
    "sonidos/musica_postcarrera.wav"
};

static const char *SFX_FILES[SFX_COUNT] = {
    "sonidos/cuenta_regresiva.wav",
    "sonidos/disparo.wav",
    "sonidos/redoble.wav",
    "sonidos/tercer_lugar.wav",
    "sonidos/segundo_lugar.wav",
    "sonidos/primer_lugar.wav",
    "sonidos/aplausos.wav",
    "sonidos/publico_ooooh.wav",
    "sonidos/ta_da.wav",
    "sonidos/click.wav"
};

static const char *SFX_NAMES[SFX_COUNT] = {
    "Cuenta regresiva", "Disparo", "Redoble", "Tercer lugar", "Segundo lugar",
    "Primer lugar", "Aplausos", "Publico: ooooh", "Ta-da / diploma", "Click"
};

void audio_manager_init(AudioManager *audio)
{
    int i, missing = 0;
    memset(audio, 0, sizeof *audio);
    audio->current_music = -1;

    if (!IsAudioDeviceReady()) InitAudioDevice();
    if (!IsAudioDeviceReady()) {
        TraceLog(LOG_WARNING, "AUDIO: dispositivo no disponible; el juego seguira sin sonido");
        return;
    }
    audio->audio_ready = 1;

    for (i = 0; i < MUSIC_COUNT; i++) {
        const char *path = assets_path("%s", MUSIC_FILES[i]);
        if (!FileExists(path)) {
            missing++;
            continue;
        }
        audio->music[i] = LoadMusicStream(path);
        if (IsMusicValid(audio->music[i])) audio->music_loaded[i] = 1;
        else TraceLog(LOG_WARNING, "AUDIO: no se pudo cargar %s", path);
    }

    for (i = 0; i < SFX_COUNT; i++) {
        const char *path = assets_path("%s", SFX_FILES[i]);
        if (!FileExists(path)) {
            missing++;
            continue;
        }
        audio->sfx[i] = LoadSound(path);
        if (IsSoundValid(audio->sfx[i])) audio->sfx_loaded[i] = 1;
        else TraceLog(LOG_WARNING, "AUDIO: no se pudo cargar %s", path);
    }

    if (missing > 0)
        TraceLog(LOG_INFO, "AUDIO: %d WAV opcionales aun no estan en assets/sonidos", missing);
}

void audio_manager_update(AudioManager *audio)
{
    if (audio->audio_ready && audio->current_music >= 0 &&
        audio->current_music < MUSIC_COUNT &&
        audio->music_loaded[audio->current_music])
        UpdateMusicStream(audio->music[audio->current_music]);
}

void audio_manager_set_music(AudioManager *audio, GameMusic id, int looped)
{
    if (!audio->audio_ready) return;
    if (id < 0 || id >= MUSIC_COUNT) {
        audio_manager_stop_music(audio);
        return;
    }
    if (audio->current_music == (int)id && IsMusicStreamPlaying(audio->music[id]))
        return;
    if (audio->current_music >= 0 && audio->current_music < MUSIC_COUNT &&
        audio->music_loaded[audio->current_music])
        StopMusicStream(audio->music[audio->current_music]);
    audio->current_music = -1;
    if (!audio->music_loaded[id]) return;
    audio->music[id].looping = looped ? true : false;
    PlayMusicStream(audio->music[id]);
    audio->current_music = id;
}

void audio_manager_stop_music(AudioManager *audio)
{
    if (audio->current_music >= 0 && audio->current_music < MUSIC_COUNT &&
        audio->music_loaded[audio->current_music])
        StopMusicStream(audio->music[audio->current_music]);
    audio->current_music = -1;
}

void audio_manager_play_sfx(AudioManager *audio, GameSfx id)
{
    if (audio->audio_ready && id >= 0 && id < SFX_COUNT && audio->sfx_loaded[id])
        PlaySound(audio->sfx[id]);
}

void audio_manager_unload(AudioManager *audio)
{
    int i;
    if (!audio->audio_ready) return;
    audio_manager_stop_music(audio);
    for (i = 0; i < MUSIC_COUNT; i++)
        if (audio->music_loaded[i]) UnloadMusicStream(audio->music[i]);
    for (i = 0; i < SFX_COUNT; i++)
        if (audio->sfx_loaded[i]) UnloadSound(audio->sfx[i]);
    CloseAudioDevice();
    memset(audio, 0, sizeof *audio);
    audio->current_music = -1;
}

const char *audio_manager_sfx_name(GameSfx sfx)
{
    return sfx >= 0 && sfx < SFX_COUNT ? SFX_NAMES[sfx] : "?";
}
