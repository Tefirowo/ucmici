#include "renderer.h"

#include "../../config.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define PI_F 3.14159265358979323846f
#define WORLD_LENGTH 10.0f

static const char *const snailFolders[SNAIL_COUNT] = {
    "Turbo", "Rayo", "Chispa", "Bombon", "Relampago"
};
static const char *const snailDisplayNames[SNAIL_COUNT] = {
    "Turbo", "Rayo", "Chispa", "Bombon", "Relampago"
};
static const Color snailColors[SNAIL_COUNT] = {
    { 83, 205, 103, 255 }, { 74, 145, 245, 255 },
    { 255, 215, 72, 255 }, { 250, 133, 190, 255 },
    { 232, 71, 66, 255 }
};
static const char *const effectPaths[AUDIO_EFFECT_COUNT] = {
    "assets/audio/click.wav", "assets/audio/roll.wav",
    "assets/audio/reveal.wav", "assets/audio/round.wav",
    "assets/audio/victory.wav", "assets/audio/defeat.wav",
    "assets/audio/crowd.wav"
};
static const char *const musicPaths[AUDIO_MUSIC_COUNT] = {
    "assets/audio/menu.ogg", "assets/audio/race.ogg",
    "assets/audio/victory.ogg"
};

static float clamp(float value, float minimum, float maximum)
{
    if (value < minimum) return minimum;
    if (value > maximum) return maximum;
    return value;
}

static void draw_centered(const char *text, int centerX, int y, int size,
                          Color color)
{
    DrawText(text, centerX - MeasureText(text, size) / 2, y, size, color);
}

static void draw_panel(Rectangle rectangle, Color color)
{
    DrawRectangleRounded(rectangle, 0.12f, 10, Fade(BLACK, 0.55f));
    rectangle.x += 2;
    rectangle.y += 2;
    rectangle.width -= 4;
    rectangle.height -= 4;
    DrawRectangleRounded(rectangle, 0.12f, 10, color);
    DrawRectangleLinesEx(rectangle, 1.0f, Fade((Color){ 230, 245, 210, 255 }, 0.2f));
}

static void create_placeholder(Renderer *renderer, int snail)
{
    RenderTexture2D target = LoadRenderTexture(160, 128);
    Color shell = snailColors[snail];
    Color shellDark = ColorBrightness(shell, -0.3f);

    BeginTextureMode(target);
    ClearBackground(BLANK);
    DrawEllipse(82, 102, 52, 13, (Color){ 50, 37, 28, 145 });
    DrawEllipse(63, 92, 48, 15, (Color){ 224, 201, 161, 255 });
    DrawCircle(112, 78, 13, (Color){ 224, 201, 161, 255 });
    DrawLineEx((Vector2){ 111, 73 }, (Vector2){ 119, 50 }, 4, (Color){ 224, 201, 161, 255 });
    DrawLineEx((Vector2){ 118, 73 }, (Vector2){ 126, 48 }, 4, (Color){ 224, 201, 161, 255 });
    DrawCircle(120, 49, 5, (Color){ 250, 244, 215, 255 });
    DrawCircle(127, 47, 5, (Color){ 250, 244, 215, 255 });
    DrawCircle(121, 49, 2, DARKGRAY);
    DrawCircle(128, 47, 2, DARKGRAY);
    DrawCircle(57, 69, 33, shellDark);
    DrawCircle(57, 67, 29, shell);
    DrawCircleLines(57, 67, 20, Fade(shellDark, 0.8f));
    DrawCircleLines(57, 67, 10, Fade(shellDark, 0.8f));
    DrawCircle(46, 56, 7, Fade(WHITE, 0.35f));
    EndTextureMode();

    renderer->placeholders[snail] = target;
}

static void load_snail_sprites(Renderer *renderer)
{
    int snail;

    for (snail = 0; snail < SNAIL_COUNT; ++snail) {
        int direction;
        create_placeholder(renderer, snail);
        for (direction = 0; direction < SPRITE_DIRECTIONS; ++direction) {
            int frame;
            char folder[160];
            snprintf(folder, sizeof folder, "assets/snails/%s/%d",
                     snailFolders[snail], direction + 1);
            for (frame = 0; frame < SPRITE_FRAMES; ++frame) {
                char path[224];
                snprintf(path, sizeof path, "%s/frame_%02d.png", folder, frame);
                if (!FileExists(path)) break;
                renderer->sprites[snail][direction][frame] = LoadTexture(path);
                renderer->externalSprite[snail][direction][frame] = 1;
            }
            if (frame == 0) {
                char path[224];
                snprintf(path, sizeof path, "%s/idle.png", folder);
                if (FileExists(path)) {
                    renderer->sprites[snail][direction][0] = LoadTexture(path);
                    renderer->externalSprite[snail][direction][0] = 1;
                    frame = 1;
                }
            }
            renderer->frameCounts[snail][direction] = frame;
            if (frame == 0) {
                renderer->sprites[snail][direction][0] =
                    renderer->placeholders[snail].texture;
                renderer->frameCounts[snail][direction] = 1;
            }
        }
    }
}

static void load_optional_audio(Renderer *renderer)
{
    int index;

    InitAudioDevice();
    if (!IsAudioDeviceReady()) return;
    for (index = 0; index < AUDIO_EFFECT_COUNT; ++index) {
        if (FileExists(effectPaths[index])) {
            renderer->effects[index] = LoadSound(effectPaths[index]);
            renderer->effectLoaded[index] = 1;
        }
    }
    for (index = 0; index < AUDIO_MUSIC_COUNT; ++index) {
        if (FileExists(musicPaths[index])) {
            renderer->music[index] = LoadMusicStream(musicPaths[index]);
            renderer->music[index].looping = 1;
            renderer->musicLoaded[index] = 1;
        }
    }
}

int renderer_init(Renderer *renderer)
{
    memset(renderer, 0, sizeof *renderer);
    renderer->activeMusic = -1;
    renderer->cameraHeight = 7.7f;
    renderer->canvas = LoadRenderTexture(GAME_WIDTH, GAME_HEIGHT);
    renderer->camera.position = (Vector3){ 3.5f, 8.0f, -18.0f };
    renderer->camera.target = (Vector3){ 0.0f, 0.4f, 0.0f };
    renderer->camera.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    renderer->camera.fovy = 42.0f;
    renderer->camera.projection = CAMERA_PERSPECTIVE;

    load_snail_sprites(renderer);
    load_optional_audio(renderer);
    return 1;
}

static int music_for_screen(GameScreen screen)
{
    if (screen == SCREEN_RACE || screen == SCREEN_PAUSED ||
        screen == SCREEN_ROUND_SUMMARY) return 1;
    if (screen == SCREEN_PODIUM || screen == SCREEN_DIPLOMA ||
        screen == SCREEN_RESULTS) return 2;
    return 0;
}

static void update_audio(Renderer *renderer, const Game *game)
{
    int desired = music_for_screen(game->screen);
    int index;

    if (!IsAudioDeviceReady()) return;
    if (desired != renderer->activeMusic) {
        if (renderer->activeMusic >= 0 &&
            renderer->musicLoaded[renderer->activeMusic]) {
            StopMusicStream(renderer->music[renderer->activeMusic]);
        }
        renderer->activeMusic = desired;
        if (renderer->musicLoaded[desired]) {
            SetMusicVolume(renderer->music[desired], game->player.musicVolume);
            PlayMusicStream(renderer->music[desired]);
        }
    }
    if (renderer->activeMusic >= 0 &&
        renderer->musicLoaded[renderer->activeMusic]) {
        SetMusicVolume(renderer->music[renderer->activeMusic],
                       game->player.musicVolume);
        UpdateMusicStream(renderer->music[renderer->activeMusic]);
    }

    if (renderer->seenSoundSerial != game->soundSerial) {
        int effect = -1;
        float volume = game->player.effectsVolume;
        switch (game->soundEvent) {
            case SOUND_CLICK: effect = 0; break;
            case SOUND_ROLL: effect = 1; break;
            case SOUND_REVEAL: effect = 2; break;
            case SOUND_ROUND: effect = 3; break;
            case SOUND_WIN: effect = 4; break;
            case SOUND_LOSS: effect = 5; break;
            case SOUND_CHEER:
                effect = 6;
                volume = game->player.crowdVolume;
                break;
            case SOUND_NONE:
                break;
        }
        if (effect >= 0 && renderer->effectLoaded[effect]) {
            SetSoundVolume(renderer->effects[effect], volume);
            PlaySound(renderer->effects[effect]);
        }
        renderer->seenSoundSerial = game->soundSerial;
    }
    for (index = 0; index < AUDIO_MUSIC_COUNT; ++index) {
        if (renderer->musicLoaded[index] && index != renderer->activeMusic) {
            UpdateMusicStream(renderer->music[index]);
        }
    }
}

void renderer_update(Renderer *renderer, const Game *game, float deltaTime)
{
    float desiredFocus = 0.0f;
    float targetX;
    float desiredHeight = 7.7f;
    float follow;

    renderer->time += deltaTime;
    if ((game->screen == SCREEN_RACE ||
         game->screen == SCREEN_ROUND_SUMMARY) &&
        game->activeParticipant >= 0 &&
        game->activeParticipant < SNAIL_COUNT) {
        desiredFocus = -4.5f + game->visualProgress[game->activeParticipant] * 4.0f;
    }
    if (game->screen == SCREEN_RESULTS) desiredFocus = 0.0f;
    if (game->screen == SCREEN_PODIUM || game->screen == SCREEN_DIPLOMA) {
        desiredFocus = 0.0f;
        desiredHeight = 6.7f;
    }
    follow = clamp(deltaTime * 1.6f, 0.0f, 1.0f);
    renderer->cameraFocusX += (desiredFocus - renderer->cameraFocusX) * follow;
    renderer->cameraHeight += (desiredHeight - renderer->cameraHeight) * follow;
    targetX = renderer->cameraFocusX;
    renderer->camera.target = (Vector3){ targetX, 0.45f, 0.0f };
    renderer->camera.position = (Vector3){
        targetX + 3.6f, renderer->cameraHeight, -17.5f
    };
    update_audio(renderer, game);
}

static void draw_tree(float x, float z, float scale, float time)
{
    float sway = sinf(time * 0.7f + x * 1.3f) * 0.08f;
    DrawCylinder((Vector3){ x, 0.7f * scale, z }, 0.22f * scale,
                 0.32f * scale, 1.4f * scale, 8,
                 (Color){ 93, 61, 43, 255 });
    DrawSphere((Vector3){ x + sway, 1.85f * scale, z },
               0.95f * scale, (Color){ 31, 94, 54, 255 });
    DrawSphere((Vector3){ x - 0.55f * scale + sway, 1.55f * scale, z + 0.1f },
               0.62f * scale, (Color){ 42, 119, 62, 255 });
    DrawSphere((Vector3){ x + 0.48f * scale + sway, 1.5f * scale, z - 0.1f },
               0.68f * scale, (Color){ 38, 108, 57, 255 });
}

static void draw_audience(float time)
{
    int i;
    for (i = 0; i < 24; ++i) {
        float x = -5.0f + (float)(i % 12) * 0.92f;
        float z = i < 12 ? -3.4f : 3.4f;
        float bob = fabsf(sinf(time * (2.1f + (float)(i % 4) * 0.2f) +
                               (float)i)) * 0.1f;
        Color color = (i % 3 == 0) ? (Color){ 220, 130, 73, 255 }
                     : (i % 3 == 1) ? (Color){ 106, 164, 222, 255 }
                                    : (Color){ 232, 196, 102, 255 };
        DrawCube((Vector3){ x, 0.24f, z }, 0.48f, 0.44f, 0.38f,
                 (Color){ 88, 59, 38, 255 });
        DrawSphere((Vector3){ x, 0.68f + bob, z }, 0.23f, color);
        DrawSphere((Vector3){ x - 0.07f, 0.72f + bob, z - 0.19f },
                   0.035f, DARKGRAY);
        DrawSphere((Vector3){ x + 0.07f, 0.72f + bob, z - 0.19f },
                   0.035f, DARKGRAY);
    }
}

static void draw_world(Renderer *renderer, const Game *game)
{
    const float laneZ[SNAIL_COUNT] = { -2.0f, -1.0f, 0.0f, 1.0f, 2.0f };
    int index;

    ClearBackground((Color){ 13, 37, 31, 255 });
    BeginMode3D(renderer->camera);
    DrawPlane((Vector3){ 0.0f, -0.22f, 0.0f }, (Vector2){ 80.0f, 60.0f },
              (Color){ 19, 62, 42, 255 });

    for (index = -5; index <= 5; ++index) {
        if (index % 2 == 0) {
            draw_tree((float)index * 2.6f, -6.4f, 1.0f,
                      renderer->time + (float)index);
        }
        if (index % 2 != 0) {
            draw_tree((float)index * 2.8f, 6.2f, 0.9f,
                      renderer->time + (float)index);
        }
    }

    DrawCube((Vector3){ 0.0f, -0.04f, 0.0f }, WORLD_LENGTH, 0.18f, 5.3f,
             (Color){ 91, 156, 74, 255 });
    DrawCube((Vector3){ 0.0f, 0.06f, 0.0f }, 9.7f, 0.05f, 4.9f,
             (Color){ 119, 177, 82, 255 });
    for (index = 0; index < SNAIL_COUNT; ++index) {
        float z = laneZ[index];
        DrawCube((Vector3){ 0.0f, 0.105f, z }, 9.5f, 0.025f, 0.78f,
                 index % 2 == 0 ? (Color){ 128, 185, 88, 255 }
                                : (Color){ 115, 173, 80, 255 });
        DrawLine3D((Vector3){ -4.75f, 0.13f, z + 0.46f },
                   (Vector3){ 4.75f, 0.13f, z + 0.46f },
                   (Color){ 208, 222, 148, 180 });
        DrawSphere((Vector3){ -4.1f, 0.19f, z - 0.34f }, 0.09f,
                   (Color){ 225, 245, 246, 205 });
        DrawSphere((Vector3){ 0.3f, 0.18f, z + 0.2f }, 0.06f,
                   (Color){ 225, 245, 246, 205 });
    }
    DrawCube((Vector3){ -4.78f, 0.24f, 0.0f }, 0.12f, 0.26f, 5.0f,
             (Color){ 250, 238, 195, 255 });
    DrawCube((Vector3){ 4.74f, 0.28f, 0.0f }, 0.19f, 0.34f, 5.0f,
             (Color){ 244, 224, 119, 255 });
    DrawCube((Vector3){ 4.74f, 0.46f, 0.0f }, 0.22f, 0.08f, 5.1f,
             (Color){ 255, 240, 156, 230 });

    draw_audience(renderer->time);
    for (index = 0; index < 18; ++index) {
        float x = -8.0f + (float)index * 0.92f;
        float y = 1.4f + 0.22f * sinf(renderer->time * 1.8f + index);
        DrawSphere((Vector3){ x, y, -2.8f + sinf(index * 0.8f) * 0.18f },
                   0.035f, Fade((Color){ 241, 252, 152, 255 },
                                0.45f + 0.4f * sinf(renderer->time + index)));
    }

    if (game->screen == SCREEN_PODIUM || game->screen == SCREEN_DIPLOMA) {
        const float podiumX[3] = { -2.5f, 0.0f, 2.5f };
        const float podiumHeight[3] = { 1.15f, 1.85f, 0.78f };
        const Color podiumColor[3] = {
            (Color){ 194, 203, 212, 255 },
            (Color){ 248, 204, 76, 255 },
            (Color){ 193, 128, 80, 255 }
        };
        for (index = 0; index < 3; ++index) {
            int position = index == 0 ? 1 : (index == 1 ? 0 : 2);
            float height = podiumHeight[index];
            DrawCube((Vector3){ podiumX[index], height / 2.0f - 0.17f, 0.0f },
                     1.85f, height, 1.35f, podiumColor[index]);
            DrawCube((Vector3){ podiumX[index], height - 0.16f, 0.0f },
                     1.93f, 0.13f, 1.42f, ColorBrightness(podiumColor[index], 0.16f));
            if (game->race.ids[position] >= 0) {
                int id = game->race.ids[position];
                int facing = 0;
                Texture2D texture = renderer->sprites[id][facing][0];
                Vector3 position3d = { podiumX[index], height + 0.74f, -0.05f };
                DrawBillboard(renderer->camera, texture, position3d, 1.45f,
                              WHITE);
            }
        }
    } else {
        for (index = 0; index < SNAIL_COUNT; ++index) {
            float progress = game->visualProgress[index];
            float snailX = -4.48f + progress * 8.95f;
            float z = laneZ[index];
            float directionX = renderer->camera.position.x - snailX;
            float directionZ = renderer->camera.position.z - z;
            int direction;
            int frame;
            Texture2D texture;
            Vector3 snailPosition = { snailX, 0.76f, z };
            Vector3 goblinPosition = { snailX - 0.65f, 0.42f, z + 0.28f };

            if (fabsf(directionX) > fabsf(directionZ)) {
                direction = directionX > 0.0f ? 2 : 0;
            } else {
                direction = directionZ < 0.0f ? 1 : 3;
            }
            frame = (int)(renderer->time * 7.0f) %
                    renderer->frameCounts[index][direction];
            texture = renderer->sprites[index][direction][frame];

            DrawCylinder((Vector3){ goblinPosition.x, goblinPosition.y, z },
                         0.13f, 0.09f, 0.34f, 8,
                         (Color){ 84, 146, 70, 255 });
            DrawSphere((Vector3){ goblinPosition.x, goblinPosition.y + 0.25f, z },
                       0.13f, (Color){ 229, 188, 143, 255 });
            DrawCylinder((Vector3){ goblinPosition.x, goblinPosition.y + 0.51f, z },
                         0.02f, 0.16f, 0.36f, 8,
                         (Color){ 67, 138, 69, 255 });
            DrawBillboard(renderer->camera, texture, snailPosition, 1.55f, WHITE);
        }
    }
    EndMode3D();
}

static void draw_title(void)
{
    DrawRectangleGradientV(0, 0, GAME_WIDTH, 170,
                           Fade((Color){ 4, 17, 15, 255 }, 0.9f),
                           Fade((Color){ 4, 17, 15, 255 }, 0.0f));
}

static void draw_menu(const Game *game)
{
    static const char *const labels[6] = {
        "CARRERA NORMAL", "CARRERA PERSONALIZADA", "APUESTAS VIRTUALES",
        "CONFIGURACION", "CREDITOS", "SALIR"
    };
    int index;
    char balance[96];

    draw_title();
    draw_centered("LA GRAN CARRERA", GAME_WIDTH / 2, 96, 58,
                  (Color){ 255, 224, 129, 255 });
    draw_centered("DE CARACOLES", GAME_WIDTH / 2, 154, 30, RAYWHITE);
    draw_centered("Bosque de Hoja Verde  |  UCM Talca 2026",
                  GAME_WIDTH / 2, 198, 20, (Color){ 220, 238, 205, 255 });

    for (index = 0; index < 6; ++index) {
        Rectangle button = { GAME_WIDTH / 2.0f - 190,
                             310.0f + (float)index * 64.0f, 380.0f, 58.0f };
        int enabled = index != 2 || game->betsEnabledAtLaunch;
        int selected = index == game->menuSelection;
        Color background = selected ? (Color){ 243, 197, 78, 245 }
                                    : (Color){ 16, 49, 39, 238 };
        draw_panel(button, background);
        draw_centered(labels[index], GAME_WIDTH / 2,
                      (int)button.y + 17, 21,
                      !enabled ? Fade(RAYWHITE, 0.42f) :
                      (selected ? (Color){ 47, 38, 20, 255 } : RAYWHITE));
    }

    snprintf(balance, sizeof balance, "Puntos virtuales: %lld   |   Apuestas: %s",
             (long long)game->player.points,
             game->betsEnabledAtLaunch ? "desbloqueadas" :
             (game->player.betsUnlocked ? "disponibles proxima sesion" :
              "bloqueadas"));
    draw_centered(balance, GAME_WIDTH / 2, 716, 20,
                  (Color){ 227, 234, 213, 255 });
    draw_centered("Flechas / raton para navegar  |  ENTER seleccionar  |  ESC salir",
                  GAME_WIDTH / 2, 758, 18, Fade(RAYWHITE, 0.78f));
}

static void draw_custom(const Game *game)
{
    char lengthText[80];
    Rectangle panel = { 330, 290, 780, 360 };
    draw_title();
    draw_centered("CARRERA PERSONALIZADA", GAME_WIDTH / 2, 120, 44,
                  (Color){ 255, 224, 129, 255 });
    draw_panel(panel, (Color){ 18, 54, 42, 242 });
    snprintf(lengthText, sizeof lengthText, "Longitud visual: %d cm",
             game->customTrackLengthCm);
    DrawText(lengthText, 385, 345, 30,
             game->customSelection == 0 ? GOLD : RAYWHITE);
    DrawText("Izquierda / derecha: ajustar en pasos de 10 cm (50-300)",
             385, 389, 19, Fade(RAYWHITE, 0.75f));
    DrawText("Semilla reproducible (entero decimal):",
             385, 452, 23, game->customSelection == 1 ? GOLD : RAYWHITE);
    DrawRectangleRounded((Rectangle){ 385, 492, 660, 54 }, 0.12f, 8,
                         (Color){ 7, 24, 21, 255 });
    DrawText(game->seedInput[0] == '\0' ? "Escribe la semilla..." : game->seedInput,
             403, 505, 26, RAYWHITE);
    DrawText("ENTER iniciar  |  TAB alternar campo  |  ESC volver",
             385, 578, 19, Fade(RAYWHITE, 0.8f));
    DrawText("Reglas fijas: 5 caracoles, 5 rondas, avances de 1 a 10 cm.",
             385, 615, 18, (Color){ 207, 231, 190, 255 });
}

static void draw_betting(const Game *game)
{
    int index;
    char line[128];
    draw_title();
    draw_centered("APUESTAS DEL BOSQUE", GAME_WIDTH / 2, 125, 45, GOLD);
    snprintf(line, sizeof line, "Saldo disponible: %lld puntos virtuales",
             (long long)game->player.points);
    draw_centered(line, GAME_WIDTH / 2, 216, 25, RAYWHITE);
    for (index = 0; index < SNAIL_COUNT; ++index) {
        Rectangle card = { 300, 290.0f + (float)index * 62.0f, 840, 54 };
        draw_panel(card, index == game->selectedSnail
            ? (Color){ 59, 86, 47, 245 } : (Color){ 14, 43, 35, 238 });
        DrawCircle(337, (int)card.y + 27, 12, snailColors[index]);
        DrawText(snailDisplayNames[index], 366, (int)card.y + 12, 24, RAYWHITE);
    }
    snprintf(line, sizeof line, "Apuesta: %lld puntos   |   Modo: %s",
             (long long)game->betAmount,
             game->mode == GAME_MODE_NORMAL ? "normal" : "personalizado");
    draw_centered(line, GAME_WIDTH / 2, 620, 24, GOLD);
    if (game->mode == GAME_MODE_CUSTOM) {
        snprintf(line, sizeof line, "Semilla: %s",
                 game->seedInput[0] == '\0' ? "(ingresa un entero)" :
                 game->seedInput);
        draw_centered(line, GAME_WIDTH / 2, 653, 19, GOLD);
    }
    draw_centered("Arriba/abajo caracol  |  Izquierda/derecha monto  |  TAB modo",
                  GAME_WIDTH / 2, 690, 18, RAYWHITE);
    draw_centered("ENTER confirmar y comenzar  |  ESC cancelar",
                  GAME_WIDTH / 2, 722, 18, RAYWHITE);
    DrawText("Premio bruto 2x si aciertas; empate en el primer puesto devuelve la apuesta.",
             300, 758, 18, Fade(RAYWHITE, 0.75f));
}

static void draw_settings(const Game *game)
{
    const char *const labels[4] = {
        "Volumen musica", "Volumen efectos", "Volumen publico",
        "Velocidad de animacion"
    };
    float values[4] = {
        game->player.musicVolume, game->player.effectsVolume,
        game->player.crowdVolume, (game->animationSpeed - 0.5f) / 1.5f
    };
    int row;
    draw_title();
    draw_centered("CONFIGURACION", GAME_WIDTH / 2, 145, 46, GOLD);
    for (row = 0; row < 4; ++row) {
        float y = 300.0f + (float)row * 87.0f;
        DrawText(labels[row], 340, (int)y, 26,
                 row == game->customSelection ? GOLD : RAYWHITE);
        DrawRectangleRounded((Rectangle){ 690, y + 3, 400, 25 }, 0.3f, 8,
                             (Color){ 11, 33, 28, 255 });
        DrawRectangleRounded((Rectangle){ 690, y + 3,
                             400.0f * clamp(values[row], 0.0f, 1.0f), 25 },
                             0.3f, 8, (Color){ 123, 194, 89, 255 });
        DrawRectangleLinesEx((Rectangle){ 690, y + 3, 400, 25 }, 1.0f,
                             Fade(RAYWHITE, 0.3f));
    }
    draw_centered("F pantalla completa  |  R cambiar resolucion  |  ENTER guardar",
                  GAME_WIDTH / 2, 700, 18, RAYWHITE);
    draw_centered("Flechas arriba/abajo seleccionar; izquierda/derecha ajustar",
                  GAME_WIDTH / 2, 733, 18, Fade(RAYWHITE, 0.78f));
}

static void draw_race_hud(const Game *game)
{
    char text[200];
    int participant;
    int displayRound = game->roundIndex;

    draw_title();
    if (game->screen == SCREEN_ROUND_SUMMARY) {
        displayRound = game->race.roundsCompleted - 1;
        snprintf(text, sizeof text, "ESTADO DE LA RONDA %d / %d",
                 displayRound + 1, ROUND_COUNT);
    } else {
        snprintf(text, sizeof text, "%s  |  RONDA %d / %d",
                 game->mode == GAME_MODE_NORMAL ? "CARRERA NORMAL" :
                 "CARRERA PERSONALIZADA", game->roundIndex + 1, ROUND_COUNT);
    }
    DrawText(text, 34, 24, 29, GOLD);
    snprintf(text, sizeof text, "Semilla: %llu",
             (unsigned long long)game->race.seed);
    DrawText(text, GAME_WIDTH - MeasureText(text, 18) - 32, 27, 18, RAYWHITE);
    snprintf(text, sizeof text, "Cronometro: %.3f s",
             game->raceElapsedSeconds);
    DrawText(text, GAME_WIDTH - MeasureText(text, 18) - 32, 54, 18,
             Fade(RAYWHITE, 0.8f));

    draw_panel((Rectangle){ 28, 90, 460, 190 },
               (Color){ 11, 33, 28, 235 });
    if (game->screen == SCREEN_ROUND_SUMMARY) {
        draw_centered("RESUMEN DE RONDA", 258, 111, 22, GOLD);
        for (participant = 0; participant < SNAIL_COUNT; ++participant) {
            snprintf(text, sizeof text, "%-11s %2d cm acumulados",
                     snailDisplayNames[participant],
                     game->race.distances[participant]);
            DrawText(text, 60, 151 + participant * 24, 19, RAYWHITE);
        }
        DrawText("ENTER continuar", 60, 254, 17, Fade(RAYWHITE, 0.7f));
    } else if (game->racePhase == RACE_PHASE_REVEAL) {
        snprintf(text, sizeof text, "%s - tirada del duende",
                 snailDisplayNames[game->activeParticipant]);
        DrawText(text, 55, 112, 22, RAYWHITE);
        snprintf(text, sizeof text, "Avance aleatorio: %d cm", game->rollValue);
        DrawText(text, 55, 151, 23, (Color){ 180, 246, 130, 255 });
        snprintf(text, sizeof text, "Operacion: %d + %d = %d cm",
                 game->rollPreviousDistance, game->rollValue,
                 game->rollPreviousDistance + game->rollValue);
        DrawText(text, 55, 190, 21, GOLD);
        snprintf(text, sizeof text, "Distancia acumulada: %d cm",
                 game->race.distances[game->activeParticipant]);
        DrawText(text, 55, 229, 20, RAYWHITE);
    } else {
        snprintf(text, sizeof text, "%s prepara la tirada...",
                 snailDisplayNames[game->activeParticipant]);
        DrawText(text, 55, 133, 23, RAYWHITE);
        DrawText("El duende consulta la suerte del bosque.",
                 55, 178, 19, Fade(RAYWHITE, 0.75f));
        DrawText("El resultado se genera al terminar la animacion.",
                 55, 218, 17, Fade(RAYWHITE, 0.65f));
    }

    for (participant = 0; participant < SNAIL_COUNT; ++participant) {
        Rectangle card = { 26.0f + (float)participant * 280.0f,
                           675.0f, 266.0f, 174.0f };
        int highlighted = game->screen == SCREEN_RACE &&
            participant == game->activeParticipant;
        draw_panel(card, highlighted ? (Color){ 55, 77, 42, 245 }
                                     : (Color){ 9, 30, 26, 235 });
        DrawRectangleRounded((Rectangle){ card.x, card.y, card.width, 8 },
                             0.3f, 8, snailColors[participant]);
        DrawText(snailDisplayNames[participant], (int)card.x + 16,
                 (int)card.y + 20, 23, RAYWHITE);
        snprintf(text, sizeof text, "%d cm",
                 game->race.distances[participant]);
        DrawText(text, (int)card.x + 16, (int)card.y + 55, 34, GOLD);
        DrawRectangleRounded((Rectangle){ card.x + 16, card.y + 105, 230, 12 },
                             0.4f, 8, (Color){ 32, 53, 38, 255 });
        DrawRectangleRounded((Rectangle){ card.x + 16, card.y + 105,
            230.0f * clamp(game->visualProgress[participant], 0.0f, 1.0f), 12 },
            0.4f, 8, snailColors[participant]);
        if (game->screen == SCREEN_RACE &&
            game->racePhase == RACE_PHASE_REVEAL &&
            participant == game->activeParticipant) {
            snprintf(text, sizeof text, "+%d cm esta ronda", game->rollValue);
        } else {
            snprintf(text, sizeof text, "Carril %d", participant + 1);
        }
        DrawText(text, (int)card.x + 16, (int)card.y + 132, 16,
                 Fade(RAYWHITE, 0.76f));
    }
    DrawText("P/ESC pausar  |  Espacio acelerar  |  arriba/abajo velocidad",
             34, 632, 17, Fade(RAYWHITE, 0.78f));
}

static void draw_results(const Game *game)
{
    int position;
    char text[200];
    draw_title();
    draw_centered("RANKING OFICIAL", GAME_WIDTH / 2, 102, 43, GOLD);
    draw_panel((Rectangle){ 245, 188, 950, 560 },
               (Color){ 9, 30, 26, 244 });
    DrawText("POSICION", 290, 220, 18, Fade(RAYWHITE, 0.7f));
    DrawText("PARTICIPANTE", 430, 220, 18, Fade(RAYWHITE, 0.7f));
    DrawText("DISTANCIA", 730, 220, 18, Fade(RAYWHITE, 0.7f));
    DrawText("TIEMPO", 905, 220, 18, Fade(RAYWHITE, 0.7f));
    DrawText("DIF.", 1080, 220, 18, Fade(RAYWHITE, 0.7f));
    for (position = 0; position < SNAIL_COUNT; ++position) {
        Rectangle row = { 275, 253.0f + (float)position * 75.0f, 890, 64 };
        Color fill = position == 0 ? (Color){ 112, 83, 26, 230 }
                                   : (Color){ 19, 51, 40, 235 };
        draw_panel(row, fill);
        snprintf(text, sizeof text, "%d",
                 race_rank_for_position(&game->race, position));
        DrawText(text, 306, (int)row.y + 16, 28, GOLD);
        DrawText(game->race.names[position], 430, (int)row.y + 16, 25, RAYWHITE);
        snprintf(text, sizeof text, "%d cm", game->race.distances[position]);
        DrawText(text, 730, (int)row.y + 16, 23, RAYWHITE);
        snprintf(text, sizeof text, "%u.%03u s",
                 game->race.timesMs[position] / 1000u,
                 game->race.timesMs[position] % 1000u);
        DrawText(text, 905, (int)row.y + 16, 22, RAYWHITE);
        snprintf(text, sizeof text, "-%d cm",
                 game->race.distances[0] - game->race.distances[position]);
        DrawText(text, 1080, (int)row.y + 16, 21, RAYWHITE);
    }
    if (race_has_unique_winner(&game->race)) {
        draw_centered("CAMPEON DE HOJA VERDE", GAME_WIDTH / 2, 642, 27, GOLD);
    } else {
        draw_centered("EMPATE EXACTO: no hay campeon unico", GAME_WIDTH / 2,
                      642, 25, GOLD);
    }
    snprintf(text, sizeof text, "Semilla: %llu   |   Copiar: C",
             (unsigned long long)game->race.seed);
    draw_centered(text, GAME_WIDTH / 2, 685, 19, RAYWHITE);
    if (game->betPlaced) {
        snprintf(text, sizeof text,
                 "Apuesta: %lld puntos - %s",
                 (long long)game->betStake,
                 game->betWon ? "ganada" :
                 (game->betRefunded ? "reembolsada" : "perdida"));
        draw_centered(text, GAME_WIDTH / 2, 719, 18, GOLD);
    }
    draw_centered("ENTER ver la presentacion del podio", GAME_WIDTH / 2,
                  786, 19, Fade(RAYWHITE, 0.8f));
}

static void draw_podium(const Game *game, float time)
{
    int position;
    char text[128];
    draw_title();
    draw_centered("EL PODIO DEL BOSQUE", GAME_WIDTH / 2, 70, 42, GOLD);
    for (position = 0; position < 3; ++position) {
        int podiumPosition = position == 0 ? 1 : (position == 1 ? 0 : 2);
        float delay = (float)(2 - position) * 0.55f;
        float alpha = clamp((time - delay) / 0.9f, 0.0f, 1.0f);
        int x = position == 0 ? GAME_WIDTH / 2 :
                (position == 1 ? 380 : GAME_WIDTH - 380);
        snprintf(text, sizeof text, "%d. %s",
                 race_rank_for_position(&game->race, podiumPosition),
                 game->race.names[podiumPosition]);
        draw_centered(text, x, 590 - position * 8, 29,
                      Fade(position == 0 ? GOLD : RAYWHITE, alpha));
        snprintf(text, sizeof text, "%d cm",
                 game->race.distances[podiumPosition]);
        draw_centered(text, x, 630 - position * 8, 21,
                      Fade(RAYWHITE, alpha));
    }
    draw_centered(race_has_unique_winner(&game->race)
                  ? "Entrada cinematografica: tercer lugar, segundo lugar y campeon"
                  : "Podio con empate: no hay campeon unico",
                  GAME_WIDTH / 2, 710, 18, Fade(RAYWHITE, 0.75f));
    draw_centered("ENTER continuar al diploma", GAME_WIDTH / 2, 754, 19, GOLD);
}

void renderer_draw(Renderer *renderer, const Game *game)
{
    char text[160];

    BeginTextureMode(renderer->canvas);
    draw_world(renderer, game);
    switch (game->screen) {
        case SCREEN_MENU:
            draw_menu(game);
            break;
        case SCREEN_CUSTOM:
            draw_custom(game);
            break;
        case SCREEN_BETTING:
            draw_betting(game);
            break;
        case SCREEN_SETTINGS:
            draw_settings(game);
            break;
        case SCREEN_CREDITS:
            draw_title();
            draw_centered("CREDITOS", GAME_WIDTH / 2, 130, 45, GOLD);
            draw_centered("Desarrollo en C99 y raylib", GAME_WIDTH / 2,
                          300, 25, RAYWHITE);
            draw_centered("Recursos graficos y musicales: por incorporar",
                          GAME_WIDTH / 2, 350, 22, RAYWHITE);
            draw_centered("Proyecto academico UCM - Talca 2026",
                          GAME_WIDTH / 2, 400, 22, RAYWHITE);
            draw_centered("ENTER / ESC volver", GAME_WIDTH / 2, 710, 20, GOLD);
            break;
        case SCREEN_RACE:
        case SCREEN_ROUND_SUMMARY:
            draw_race_hud(game);
            break;
        case SCREEN_PAUSED:
            draw_race_hud(game);
            DrawRectangle(0, 0, GAME_WIDTH, GAME_HEIGHT, Fade(BLACK, 0.64f));
            draw_panel((Rectangle){ 450, 335, 540, 210 },
                       (Color){ 19, 55, 42, 250 });
            draw_centered("CARRERA EN PAUSA", GAME_WIDTH / 2, 370, 34, GOLD);
            draw_centered("ENTER o P reanudar", GAME_WIDTH / 2, 438, 22, RAYWHITE);
            draw_centered("La pausa no genera tiradas ni altera distancias.",
                          GAME_WIDTH / 2, 478, 18, RAYWHITE);
            break;
        case SCREEN_RESULTS:
            draw_results(game);
            break;
        case SCREEN_PODIUM:
            draw_podium(game, game->stateTimer);
            break;
        case SCREEN_DIPLOMA:
            DrawRectangle(0, 0, GAME_WIDTH, GAME_HEIGHT, Fade(BLACK, 0.52f));
            draw_panel((Rectangle){ 250, 220, 940, 470 },
                       (Color){ 242, 235, 197, 250 });
            draw_centered("DIPLOMA DE CRONOMETRADOR OFICIAL",
                          GAME_WIDTH / 2, 282, 34, (Color){ 42, 66, 49, 255 });
            draw_centered("Carrera de Caracoles", GAME_WIDTH / 2, 360, 28,
                          (Color){ 42, 66, 49, 255 });
            draw_centered("UCM - Hoja Verde 2026", GAME_WIDTH / 2, 404, 24,
                          (Color){ 42, 66, 49, 255 });
            draw_centered("Firmado por el Buho Sabio", GAME_WIDTH / 2, 500, 23,
                          (Color){ 77, 62, 44, 255 });
            draw_centered("ENTER volver al menu", GAME_WIDTH / 2, 625, 19,
                          (Color){ 42, 66, 49, 255 });
            break;
        case SCREEN_EXIT:
            break;
    }

    if (game->noticeTimer > 0.0f && game->notice[0] != '\0') {
        Rectangle notice = { 320, GAME_HEIGHT - 68.0f, 800, 42 };
        draw_panel(notice, (Color){ 23, 58, 42, 245 });
        draw_centered(game->notice, GAME_WIDTH / 2, GAME_HEIGHT - 57, 17,
                      RAYWHITE);
    }
    if (game->screen == SCREEN_MENU) {
        snprintf(text, sizeof text, "%u carreras completadas",
                 (unsigned)game->player.gamesPlayed);
        DrawText(text, 24, GAME_HEIGHT - 34, 16, Fade(RAYWHITE, 0.58f));
    }
    EndTextureMode();

    BeginDrawing();
    ClearBackground(BLACK);
    DrawTexturePro(renderer->canvas.texture,
        (Rectangle){ 0.0f, 0.0f, (float)GAME_WIDTH, -(float)GAME_HEIGHT },
        (Rectangle){ 0.0f, 0.0f, (float)GetScreenWidth(),
                     (float)GetScreenHeight() },
        (Vector2){ 0.0f, 0.0f }, 0.0f, WHITE);
    EndDrawing();
}

void renderer_shutdown(Renderer *renderer)
{
    int snail;
    int direction;
    int frame;
    int index;

    if (IsAudioDeviceReady()) {
        for (index = 0; index < AUDIO_EFFECT_COUNT; ++index) {
            if (renderer->effectLoaded[index]) UnloadSound(renderer->effects[index]);
        }
        for (index = 0; index < AUDIO_MUSIC_COUNT; ++index) {
            if (renderer->musicLoaded[index]) UnloadMusicStream(renderer->music[index]);
        }
        CloseAudioDevice();
    }

    for (snail = 0; snail < SNAIL_COUNT; ++snail) {
        for (direction = 0; direction < SPRITE_DIRECTIONS; ++direction) {
            for (frame = 0; frame < SPRITE_FRAMES; ++frame) {
                if (renderer->externalSprite[snail][direction][frame]) {
                    UnloadTexture(renderer->sprites[snail][direction][frame]);
                }
            }
        }
        if (renderer->placeholders[snail].id != 0) {
            UnloadRenderTexture(renderer->placeholders[snail]);
        }
    }
    if (renderer->canvas.id != 0) UnloadRenderTexture(renderer->canvas);
}
