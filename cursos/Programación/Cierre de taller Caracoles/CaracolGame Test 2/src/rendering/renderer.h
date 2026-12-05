#ifndef CARACOL_RENDERER_H
#define CARACOL_RENDERER_H

#include "../core/game.h"

#include "raylib.h"

#define SPRITE_DIRECTIONS 4
#define SPRITE_FRAMES 16
#define AUDIO_EFFECT_COUNT 7
#define AUDIO_MUSIC_COUNT 3

typedef struct {
    Camera3D camera;
    RenderTexture2D canvas;
    RenderTexture2D placeholders[SNAIL_COUNT];
    Texture2D sprites[SNAIL_COUNT][SPRITE_DIRECTIONS][SPRITE_FRAMES];
    int frameCounts[SNAIL_COUNT][SPRITE_DIRECTIONS];
    int externalSprite[SNAIL_COUNT][SPRITE_DIRECTIONS][SPRITE_FRAMES];
    Sound effects[AUDIO_EFFECT_COUNT];
    int effectLoaded[AUDIO_EFFECT_COUNT];
    Music music[AUDIO_MUSIC_COUNT];
    int musicLoaded[AUDIO_MUSIC_COUNT];
    int activeMusic;
    unsigned seenSoundSerial;
    float time;
    float cameraFocusX;
    float cameraHeight;
} Renderer;

int renderer_init(Renderer *renderer);
void renderer_update(Renderer *renderer, const Game *game, float deltaTime);
void renderer_draw(Renderer *renderer, const Game *game);
void renderer_shutdown(Renderer *renderer);

#endif
