/*
 * main.c - Partida completa y presentacion de La Gran Carrera de Caracoles.
 *
 * La logica vive en Race; este archivo solo avanza estados visuales y llama
 * a race_roll() una sola vez durante GOBLIN_ROLL.
 */
#include "raylib.h"
#include "rlgl.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"
#include "core/random.h"
#include "core/pacing.h"
#include "audio/audio_manager.h"
#include "race/race.h"
#include "race/snail.h"
#include "race/ranking.h"
#include "rendering/renderer.h"
#include "rendering/galeria.h"

typedef enum {
    APP_MENU = 0,
    APP_CUSTOM,
    APP_INTRO,
    APP_COUNTDOWN,
    APP_ROUND_START,
    APP_GOBLIN_ROLL,
    APP_RESULT_REVEAL,
    APP_ROUND_SUMMARY,
    APP_RANKING,
    APP_PODIUM,
    APP_FINAL,
    APP_PAUSED,
    APP_DEBUG
} AppState;

typedef enum {
    MODE_LOGIC = 0,
    MODE_REAL
} GameMode;

typedef struct {
    AppState state;
    AppState paused_from;
    AppState debug_return;
    float state_t;
    int roll_started;
    int roll_done;
    int ranking_ready;
    int ranking_step;
    int menu_selection;
    int real_mode;
    int podium_revealed;
    int start_shot_played;
    int final_tada_played;
    int debug_unlocked;
    int debug_sfx_selection;
    int konami_index;
    float debug_return_t;
    Race race;
    Race menu_race;
    Ranking ranking;
    RollResult last_roll;
    Pacing pacing;
    Rng menu_rng;
    float menu_distance[NUM_CARACOLES];
    float menu_speed[NUM_CARACOLES];
    float menu_speed_change[NUM_CARACOLES];
    float pista;
} App;

static const int KONAMI_KEYS[] = {
    KEY_UP, KEY_UP, KEY_DOWN, KEY_DOWN, KEY_LEFT, KEY_RIGHT,
    KEY_LEFT, KEY_RIGHT, KEY_B, KEY_A
};

static int key_enter_pressed(void)
{
    return IsKeyPressed(KEY_ENTER) ||
#ifdef KEY_KP_ENTER
           IsKeyPressed(KEY_KP_ENTER);
#else
           0;
#endif
}

static void draw_panel(int x, int y, int w, int h, Color fill, Color border)
{
    DrawRectangle(x, y, w, h, fill);
    DrawRectangleLinesEx((Rectangle){ (float)x, (float)y, (float)w, (float)h }, 2.0f, border);
}

static void draw_centered(const char *text, int y, int size, Color color)
{
    int w = MeasureText(text, size);
    DrawText(text, (GetScreenWidth() - w) / 2, y, size, color);
}

static void reset_race(App *app)
{
    race_init(&app->race, seed_from_clock());
    app->ranking_ready = 0;
    app->ranking_step = 0;
    app->roll_started = 0;
    app->roll_done = 0;
    app->start_shot_played = 0;
    app->state_t = 0.0f;
    memset(&app->last_roll, 0, sizeof app->last_roll);
}

static void set_game_mode(App *app, GameMode mode)
{
    app->real_mode = mode == MODE_REAL;
    app->pacing = pacing_default();
    app->pacing.intro = 7.0f;
    if (app->real_mode) {
        app->pacing.roll_windup = 0.26f;
        app->pacing.roll_reveal = 0.08f;
        app->pacing.round_summary = 0.12f;
        app->pacing.sort_calc = 0.45f;
    }
}

static void init_menu_race(App *app)
{
    int i;
    rng_seed(&app->menu_rng, 0xCA2AC01ULL);
    race_init(&app->menu_race, 0xCA2AC01ULL);
    for (i = 0; i < NUM_CARACOLES; i++) {
        app->menu_distance[i] = (float)(i * 19);
        app->menu_speed[i] = (float)rng_range(&app->menu_rng, 5, 18);
        app->menu_speed_change[i] = (float)rng_range(&app->menu_rng, 5, 18) * 0.1f;
        app->menu_race.distancias[i] = (int)app->menu_distance[i];
    }
}

static void update_menu_race(App *app, float dt)
{
    int i;
    for (i = 0; i < NUM_CARACOLES; i++) {
        app->menu_speed_change[i] -= dt;
        if (app->menu_speed_change[i] <= 0.0f) {
            app->menu_speed[i] = (float)rng_range(&app->menu_rng, 5, 20);
            app->menu_speed_change[i] = (float)rng_range(&app->menu_rng, 8, 24) * 0.1f;
        }
        app->menu_distance[i] += app->menu_speed[i] * dt;
        if (app->menu_distance[i] >= 100.0f) {
            app->menu_distance[i] -= 100.0f;
            app->menu_speed[i] = (float)rng_range(&app->menu_rng, 5, 20);
        }
        app->menu_race.distancias[i] = (int)app->menu_distance[i];
    }
}

static void enter_state(App *app, AppState state)
{
    app->state = state;
    app->state_t = 0.0f;
    app->roll_started = 0;
    app->roll_done = 0;
    if (state == APP_COUNTDOWN) app->start_shot_played = 0;
    if (state == APP_PODIUM) app->podium_revealed = 0;
    if (state == APP_FINAL) app->final_tada_played = 0;
}

static void format_minutes(char *buf, int buf_size, int minutes)
{
    snprintf(buf, buf_size, "%dh %02dmin", minutes / 60, minutes % 60);
}

static void draw_menu(App *app)
{
    int cx = GetScreenWidth() / 2;
    int cy = GetScreenHeight();
    const char *labels[3] = {
        "MODO LOGICA  -  tiradas y operaciones visibles",
        "CARRERA REAL  -  ritmo rapido y sin interrupciones",
        "PERSONALIZAR PISTA"
    };
    int i, row_y = cy - 184;

    DrawRectangle(0, 0, GetScreenWidth(), 94, (Color){ 17, 26, 23, 155 });
    draw_centered("LA GRAN CARRERA DE CARACOLES", 22, 38,
                  (Color){ 255, 224, 145, 255 });
    draw_centered("Elige como quieres correr", 64, 18, RAYWHITE);

    DrawRectangle(0, cy - 218, GetScreenWidth(), 218, (Color){ 17, 26, 23, 185 });
    for (i = 0; i < 3; i++) {
        int y = row_y + i * 54;
        Color text = i == app->menu_selection ? (Color){ 255, 224, 145, 255 } : RAYWHITE;
        if (i == app->menu_selection)
            draw_panel(cx - 370, y - 6, 740, 44, (Color){ 49, 65, 50, 225 },
                       (Color){ 214, 181, 100, 255 });
        draw_centered(labels[i], y + 4, 20, text);
    }
    draw_centered("Flechas: elegir     ENTER: confirmar", cy - 32, 17, LIGHTGRAY);
}

static void draw_custom(App *app)
{
    int cx = GetScreenWidth() / 2;
    int cy = GetScreenHeight() / 2;
    char pista[64];
    draw_panel(cx - 280, cy - 170, 560, 340, (Color){ 26, 31, 28, 235 },
               (Color){ 214, 181, 100, 255 });
    draw_centered("CARRERA PERSONALIZADA", cy - 126, 32, RAYWHITE);
    snprintf(pista, sizeof pista, "Largo visual: %.0f cm", app->pista);
    draw_centered(pista, cy - 48, 28, (Color){ 255, 224, 145, 255 });
    draw_centered("[  ]  cambiar longitud", cy + 8, 20, LIGHTGRAY);
    draw_centered(app->real_mode ? "Modo: CARRERA REAL (R cambia)" :
                  "Modo: LOGICA (R cambia)", cy + 54, 18, LIGHTGRAY);
    draw_centered("ENTER  comenzar", cy + 92, 22, (Color){ 180, 220, 170, 255 });
    draw_centered("ESC  volver", cy + 132, 18, LIGHTGRAY);
}

static void draw_intro(App *app)
{
    float fade = app->state_t < 1.0f ? app->state_t : 1.0f;
    unsigned char a = (unsigned char)(fade * 220.0f);
    int cx = GetScreenWidth() / 2;
    const char *phase = app->state_t < 1.7f ? "LAS GRADAS" :
                        app->state_t < 3.4f ? "LOS DUENDES" :
                        app->state_t < 5.0f ? "LA PISTA" : "LOS CARACOLES";
    draw_panel(cx - 320, 90, 640, 150, (Color){ 20, 27, 24, a },
               (Color){ 238, 205, 128, a });
    draw_centered(phase, 118, 34, RAYWHITE);
    draw_centered("Cinco caracoles. Una carrera.", 168, 22,
                  (Color){ 255, 224, 145, 255 });
}

static void draw_countdown(App *app)
{
    const char *text = app->state_t < 1.0f ? "3" :
                       app->state_t < 2.0f ? "2" :
                       app->state_t < 3.0f ? "1" : "¡YA!";
    int size = app->state_t < 3.0f ? 116 : 88;
    draw_panel(GetScreenWidth() / 2 - 160, GetScreenHeight() / 2 - 110, 320, 220,
               (Color){ 18, 26, 22, 185 }, (Color){ 238, 205, 128, 255 });
    draw_centered(text, GetScreenHeight() / 2 - size / 2, size,
                  app->state_t < 3.0f ? (Color){ 255, 224, 145, 255 } : RED);
}

static void draw_round_start(App *app)
{
    char title[64];
    int cx = GetScreenWidth() / 2;
    snprintf(title, sizeof title, "RONDA %d / %d",
             app->race.ronda_actual + 1, NUM_RONDAS);
    draw_panel(cx - 230, 95, 460, 112, (Color){ 29, 35, 31, 225 },
               (Color){ 238, 205, 128, 255 });
    draw_centered(title, 118, 34, (Color){ 255, 224, 145, 255 });
    draw_centered("Los duendes estan preparando las tiradas", 166, 18, RAYWHITE);
}

static void draw_real_hud(App *app)
{
    char buf[128];
    int leader = race_leader(&app->race);
    const SnailInfo *info = snail_info(leader);
    DrawRectangle(18, 18, 270, 58, (Color){ 21, 28, 24, 205 });
    snprintf(buf, sizeof buf, "RONDA %d / %d", app->race.ronda_actual + 1, NUM_RONDAS);
    DrawText(buf, 32, 26, 20, (Color){ 255, 224, 145, 255 });
    snprintf(buf, sizeof buf, "Lider: %s  %d cm", info ? info->nombre : "?",
             app->race.distancias[leader]);
    DrawText(buf, 32, 51, 15, RAYWHITE);
}

static void draw_goblin_windup(App *app)
{
    char title[96];
    int cx = GetScreenWidth() / 2;
    const SnailInfo *snail = snail_info(app->race.siguiente);
    snprintf(title, sizeof title, "Turno de %s",
             snail ? snail->nombre : "caracol");
    draw_panel(cx - 220, 92, 440, 112, (Color){ 29, 35, 31, 225 },
               (Color){ 238, 205, 128, 255 });
    draw_centered(title, 116, 30, (Color){ 255, 224, 145, 255 });
    draw_centered("El duende prepara el dado...", 164, 18, RAYWHITE);
}

static void draw_reveal(App *app)
{
    char operation[96], name[64], distance[64];
    int cx = GetScreenWidth() / 2;
    const SnailInfo *snail = snail_info(app->last_roll.caracol);
    if (!snail) return;

    snprintf(name, sizeof name, "%s lanza", snail->nombre);
    snprintf(operation, sizeof operation, "%d + %d = %d cm",
             app->last_roll.distancia_previa,
             app->last_roll.avance,
             app->last_roll.distancia_nueva);
    snprintf(distance, sizeof distance, "Tirada: %d cm", app->last_roll.avance);

    draw_panel(cx - 250, 86, 500, 170, (Color){ 26, 31, 28, 235 },
               (Color){ 238, 205, 128, 255 });
    draw_centered(name, 104, 24, RAYWHITE);
    draw_centered(distance, 142, 38, (Color){ 255, 224, 145, 255 });
    draw_centered(operation, 196, 22, RAYWHITE);
}

static void draw_round_summary(App *app)
{
    int x = 24, y = 70, w = 390;
    int i;
    char buf[96];
    int ronda = app->race.ronda_actual;
    if (ronda > 0) ronda--;

    draw_panel(x, y, w, 310, (Color){ 25, 30, 27, 230 },
               (Color){ 205, 181, 118, 255 });
    snprintf(buf, sizeof buf, "ESTADO DE LA RONDA %d", ronda + 1);
    DrawText(buf, x + 18, y + 16, 22, (Color){ 255, 224, 145, 255 });
    for (i = 0; i < NUM_CARACOLES; i++) {
        const SnailInfo *snail = snail_info(i);
        snprintf(buf, sizeof buf, "%d. %-10s %3d cm",
                 i + 1, snail ? snail->nombre : "?", app->race.distancias[i]);
        DrawText(buf, x + 22, y + 58 + i * 42, 20,
                 i == race_leader(&app->race) ? GOLD : RAYWHITE);
    }
}

static void draw_ranking(App *app)
{
    int cx = GetScreenWidth() / 2;
    int x = cx - 300, y = 74, w = 600;
    int i;
    char buf[128];

    draw_panel(x, y, w, 390, (Color){ 25, 30, 27, 238 },
               (Color){ 238, 205, 128, 255 });
    draw_centered("ORDEN FINAL - BUBBLE SORT", y + 18, 26,
                  (Color){ 255, 224, 145, 255 });

    for (i = 0; i < NUM_CARACOLES; i++) {
        int id = app->ranking.ids[i];
        int visible = i <= app->ranking_step;
        if (!visible) continue;
        format_minutes(buf, sizeof buf, app->ranking.tiempos[i]);
        DrawText(TextFormat("%d. %s", i + 1, app->ranking.nombres[i]),
                 x + 30, y + 72 + i * 54, 22, i == 0 ? GOLD : RAYWHITE);
        DrawText(TextFormat("%d cm  |  %s", app->ranking.distancias[i], buf),
                 x + 240, y + 74 + i * 54, 20, RAYWHITE);
        if (app->ranking.cantidad_campeones > 1 && i < app->ranking.cantidad_campeones)
            DrawText("EMPATE TOTAL", x + 430, y + 74 + i * 54, 16,
                     (Color){ 180, 220, 170, 255 });
        (void)id;
    }
}

static void draw_podium(App *app)
{
    int rank, row = 0;
    draw_centered("PODIO FINAL", 38, 32, (Color){ 255, 224, 145, 255 });
    for (rank = 2; rank >= 0; rank--) {
        if (app->podium_revealed < 3 - rank) continue;
        DrawText(TextFormat("%d°  %s", rank + 1, app->ranking.nombres[rank]),
                 GetScreenWidth() / 2 - 150, 88 + row * 32, 21,
                 rank == 0 ? GOLD : RAYWHITE);
        row++;
    }
}

static void draw_debug_menu(App *app)
{
    int i, cx = GetScreenWidth() / 2, cy = GetScreenHeight() / 2;
    draw_panel(cx - 330, cy - 250, 660, 500, (Color){ 20, 27, 24, 245 },
               (Color){ 255, 70, 220, 255 });
    draw_centered("MODO TESTER", cy - 220, 30, (Color){ 255, 70, 220, 255 });
    draw_centered("ENTER: reproducir sonido   G: galeria de sprites", cy - 176, 17, RAYWHITE);
    for (i = 0; i < SFX_COUNT; i++) {
        Color color = i == app->debug_sfx_selection ?
                      (Color){ 255, 224, 145, 255 } : RAYWHITE;
        DrawText(TextFormat("%s%s", i == app->debug_sfx_selection ? "> " : "  ",
                            audio_manager_sfx_name((GameSfx)i)),
                 cx - 250, cy - 134 + i * 30, 19, color);
    }
    draw_centered("ESC: cerrar modo tester", cy + 213, 17, LIGHTGRAY);
}

static void draw_final(App *app)
{
    int cx = GetScreenWidth() / 2;
    int x = cx - 425, y = 52, w = 850, h = 570;
    int i;
    int champions = app->ranking.cantidad_campeones;
    char time[48], winners[192] = "";
    size_t used = 0;
    Color ink = { 73, 52, 34, 255 };
    Color parchment = { 244, 230, 190, 250 };

    if (champions < 1) champions = 1;
    if (champions > NUM_CARACOLES) champions = NUM_CARACOLES;
    for (i = 0; i < champions && used < sizeof winners - 1; i++) {
        int written = snprintf(winners + used, sizeof winners - used, "%s%s",
                               i == 0 ? "" : "  /  ", app->ranking.nombres[i]);
        if (written < 0) break;
        if ((size_t)written >= sizeof winners - used) {
            used = sizeof winners - 1;
            break;
        }
        used += (size_t)written;
    }

    draw_panel(x, y, w, h, parchment, (Color){ 176, 127, 54, 255 });
    DrawRectangleLinesEx((Rectangle){ (float)x + 12.0f, (float)y + 12.0f,
                                      (float)w - 24.0f, (float)h - 24.0f },
                         1.0f, (Color){ 194, 154, 82, 255 });
    draw_centered(champions > 1 ? "DIPLOMA DE CAMPEONES" : "DIPLOMA DE CAMPEON",
                  y + 30, 32, ink);
    draw_centered("La Gran Carrera de Caracoles certifica que",
                  y + 84, 19, ink);
    draw_centered(winners, y + 126, champions > 2 ? 25 : 39,
                  (Color){ 118, 72, 32, 255 });
    draw_centered(champions > 1 ? "ha compartido el primer lugar" :
                  "ha conquistado el primer lugar", y + 184, 23, ink);
    format_minutes(time, sizeof time, app->ranking.tiempos[0]);
    draw_centered(TextFormat("%d cm  |  Tiempo oficial: %s",
                             app->ranking.distancias[0], time),
                  y + 222, 20, ink);

    DrawCircle(cx + 318, y + 327, 49.0f, (Color){ 183, 132, 47, 255 });
    DrawCircleLines(cx + 318, y + 327, 40.0f, (Color){ 250, 222, 152, 255 });
    DrawText("1", cx + 307, y + 299, 54, (Color){ 255, 239, 191, 255 });
    draw_centered("PODIO OFICIAL", y + 288, 18, ink);
    for (i = 0; i < NUM_CARACOLES; i++) {
        const SnailInfo *snail = snail_info(app->ranking.ids[i]);
        DrawText(TextFormat("%d. %-12s  %d cm", i + 1,
                            snail ? snail->nombre : app->ranking.nombres[i],
                            app->ranking.distancias[i]),
                 x + 48, y + 326 + i * 29, 17,
                 i == 0 ? (Color){ 126, 80, 29, 255 } : ink);
    }

    DrawLine(x + 54, y + 500, x + 300, y + 500, (Color){ 131, 100, 65, 255 });
    DrawLine(x + 550, y + 500, x + 796, y + 500, (Color){ 131, 100, 65, 255 });
    DrawText("Comision de carrera", x + 82, y + 508, 15, ink);
    DrawText("La Gran Carrera", x + 611, y + 508, 15, ink);
    draw_centered(TextFormat("Semilla: %llu",
                             (unsigned long long)app->race.seed),
                  y + 542, 14, (Color){ 103, 87, 67, 255 });
    draw_centered("ENTER / N: nueva carrera     ESC: menu", y + h + 18,
                  18, RAYWHITE);
}

static void draw_pause(void)
{
    int cx = GetScreenWidth() / 2, cy = GetScreenHeight() / 2;
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(),
                  (Color){ 10, 12, 11, 180 });
    draw_panel(cx - 220, cy - 120, 440, 240, (Color){ 24, 29, 26, 245 },
               (Color){ 238, 205, 128, 255 });
    draw_centered("PAUSA", cy - 74, 36, RAYWHITE);
    draw_centered("ESC para continuar", cy - 10, 21,
                  (Color){ 180, 220, 170, 255 });
    draw_centered("M volver al menu", cy + 35, 18, LIGHTGRAY);
}

static void set_podium_visuals(App *app, Renderer *r)
{
    int i;
    ranking_from_race(&app->race, &app->ranking);
    app->ranking_ready = 1;
    for (i = 0; i < NUM_CARACOLES; i++) {
        int id = app->ranking.ids[i];
        int champion = i < app->ranking.cantidad_campeones;
        renderer_gnome_pose(r, id, champion ? RP_FELIZ : RP_TRISTE, 0.0f);
        renderer_snail_state(r, id,
                             i == 0 ? ESTADO_ESFUERZO :
                             i == NUM_CARACOLES - 1 ? ESTADO_CANSADO :
                             ESTADO_NORMAL,
                             0.0f);
    }
    renderer_crowd_mood(r, CROWD_ESPECTANTE);
}

static void update_app(App *app, Renderer *r, AudioManager *audio, float dt)
{
    int reveal_count;
    if (app->state == APP_PAUSED || app->state == APP_DEBUG) return;
    app->state_t += dt;

    switch (app->state) {
    case APP_MENU:
    case APP_CUSTOM:
    case APP_PAUSED:
    case APP_DEBUG:
        break;

    case APP_INTRO:
        if (app->state_t < 1.15f) cam_set_shot(&r->cam, SHOT_OVERVIEW);
        else if (app->state_t < 2.25f) cam_set_shot(&r->cam, SHOT_START);
        else if (app->state_t < 3.35f) {
            cam_set_shot_smooth(&r->cam, SHOT_TRACKING);
            r->cam.focus_lane = app->race.siguiente;
        } else if (app->state_t < 4.45f) {
            cam_set_shot(&r->cam, SHOT_LANE);
            r->cam.focus_lane = 2;
        } else if (app->state_t < 5.55f)
            cam_set_shot_smooth(&r->cam, SHOT_FINISH);
        else cam_set_shot(&r->cam, SHOT_PACK);
        if (app->state_t >= app->pacing.intro) enter_state(app, APP_COUNTDOWN);
        break;

    case APP_COUNTDOWN:
        cam_set_shot(&r->cam, SHOT_OVERVIEW);
        if (!app->start_shot_played && app->state_t >= 3.0f) {
            audio_manager_play_sfx(audio, SFX_START_SHOT);
            app->start_shot_played = 1;
        }
        if (app->state_t >= 3.4f) enter_state(app, APP_ROUND_START);
        break;

    case APP_ROUND_START:
        if (app->race.siguiente < 3) {
            cam_set_shot_smooth(&r->cam, SHOT_TRACKING);
            r->cam.focus_lane = app->race.siguiente;
        } else {
            cam_set_shot_smooth(&r->cam, SHOT_OVERVIEW);
        }
        if (app->state_t >= (app->real_mode ? 0.18f : 0.8f))
            enter_state(app, APP_GOBLIN_ROLL);
        break;

    case APP_GOBLIN_ROLL:
        if (app->race.siguiente < 3) {
            cam_set_shot_smooth(&r->cam, SHOT_TRACKING);
            r->cam.focus_lane = app->race.siguiente;
        } else {
            cam_set_shot_smooth(&r->cam, SHOT_OVERVIEW);
        }
        if (!app->roll_started) {
            renderer_gnome_pose(r, app->race.siguiente, RP_TIRANDO, app->pacing.roll_windup);
            app->roll_started = 1;
        }
        if (!app->roll_done && app->state_t >= app->pacing.roll_windup) {
            if (race_roll_next(&app->race, &app->last_roll) == RACE_OK) {
                app->roll_done = 1;
                if (app->last_roll.avance >= 8)
                    renderer_snail_state(r, app->last_roll.caracol, ESTADO_ESFUERZO, 1.6f);
                else if (app->last_roll.avance <= 3)
                    renderer_snail_state(r, app->last_roll.caracol, ESTADO_CANSADO, 1.6f);
                else
                    renderer_snail_state(r, app->last_roll.caracol, ESTADO_NORMAL, 1.6f);
                if (app->last_roll.avance >= 9) cam_shake(&r->cam, 0.25f);
                enter_state(app, APP_RESULT_REVEAL);
            }
        }
        break;

    case APP_RESULT_REVEAL:
        if (app->last_roll.caracol < 3) {
            cam_set_shot_smooth(&r->cam, SHOT_TRACKING);
            r->cam.focus_lane = app->last_roll.caracol;
        } else {
            cam_set_shot_smooth(&r->cam, SHOT_OVERVIEW);
        }
        if (app->state_t >= app->pacing.roll_reveal)
            enter_state(app, APP_ROUND_SUMMARY);
        break;

    case APP_ROUND_SUMMARY:
        if (app->last_roll.caracol < 3) {
            cam_set_shot_smooth(&r->cam, SHOT_TRACKING);
            r->cam.focus_lane = app->last_roll.caracol;
        } else {
            cam_set_shot_smooth(&r->cam, SHOT_OVERVIEW);
        }
        if (app->state_t >= app->pacing.round_summary) {
            if (race_finished(&app->race)) {
                ranking_from_race(&app->race, &app->ranking);
                app->ranking_ready = 1;
                enter_state(app, APP_RANKING);
            } else {
                enter_state(app, APP_ROUND_START);
            }
        }
        break;

    case APP_RANKING:
        cam_set_shot(&r->cam, SHOT_OVERVIEW);
        app->ranking_step = (int)((app->state_t / app->pacing.sort_calc) *
                                  NUM_CARACOLES);
        if (app->ranking_step > NUM_CARACOLES) app->ranking_step = NUM_CARACOLES;
        if (app->state_t >= app->pacing.sort_calc) {
            set_podium_visuals(app, r);
            enter_state(app, APP_PODIUM);
        }
        break;

    case APP_PODIUM:
        cam_set_shot(&r->cam, SHOT_PODIUM);
        reveal_count = app->state_t >= 6.3f ? 3 :
                       app->state_t >= 4.2f ? 2 :
                       app->state_t >= 2.1f ? 1 : 0;
        if (reveal_count > app->podium_revealed) {
            app->podium_revealed = reveal_count;
            renderer_show_podium(r, &app->ranking, reveal_count);
            audio_manager_play_sfx(audio, reveal_count == 1 ? SFX_THIRD_PLACE :
                                   reveal_count == 2 ? SFX_SECOND_PLACE : SFX_FIRST_PLACE);
            if (reveal_count == 3)
                renderer_crowd_mood(r, CROWD_CELEBRACION);
            if (reveal_count < 3) audio_manager_play_sfx(audio, SFX_DRUMROLL);
        }
        if (app->state_t >= app->pacing.podium) enter_state(app, APP_FINAL);
        break;

    case APP_FINAL:
        cam_set_shot(&r->cam, SHOT_PODIUM);
        break;
    }
}

    static int konami_key_pressed(void)
{
        return GetKeyPressed();
    }

    static int konami_update(App *app)
    {
        int key = konami_key_pressed();
        int count = (int)(sizeof KONAMI_KEYS / sizeof KONAMI_KEYS[0]);
        if (key == 0) return 0;
        if (key == KONAMI_KEYS[app->konami_index]) app->konami_index++;
        else app->konami_index = key == KONAMI_KEYS[0] ? 1 : 0;
        if (app->konami_index < count) return 0;
        app->konami_index = 0;
        return 1;
    }

    static void audio_state_enter(App *app, Renderer *r, AudioManager *audio, AppState state)
    {
        switch (state) {
        case APP_MENU:
            renderer_clear_podium(r);
            renderer_crowd_mood(r, CROWD_MIRANDO);
            cam_set_shot(&r->cam, SHOT_OVERVIEW);
            audio_manager_set_music(audio, MUSIC_MENU, 1);
            break;
        case APP_INTRO:
            renderer_clear_podium(r);
            renderer_crowd_mood(r, CROWD_ESPECTANTE);
            audio_manager_set_music(audio, MUSIC_PRESENTATION, 0);
            break;
        case APP_COUNTDOWN:
            audio_manager_play_sfx(audio, SFX_COUNTDOWN);
            break;
        case APP_ROUND_START:
            audio_manager_set_music(audio, MUSIC_RACE, 1);
            break;
        case APP_RANKING:
            renderer_crowd_mood(r, CROWD_ESPECTANTE);
            audio_manager_play_sfx(audio, SFX_CROWD_OOOH);
            audio_manager_set_music(audio, MUSIC_POST_RACE, 0);
            break;
        case APP_PODIUM:
            app->podium_revealed = 0;
            renderer_show_podium(r, &app->ranking, 0);
            r->cam.yaw_offset = 0.0f;
            cam_set_shot(&r->cam, SHOT_PODIUM);
            audio_manager_play_sfx(audio, SFX_DRUMROLL);
            break;
        case APP_FINAL:
            app->final_tada_played = 0;
            renderer_confetti_burst(r, app->race.seed);
            audio_manager_play_sfx(audio, SFX_APPLAUSE);
            break;
        default:
            break;
        }
    }

    static void handle_app_input(App *app, Renderer *r, AudioManager *audio)
    {
        AppState old_state = app->state;
        if (IsKeyPressed(KEY_F11)) ToggleFullscreen();

        if (!app->debug_unlocked && app->state == APP_MENU && konami_update(app)) {
            app->debug_unlocked = 1;
            app->debug_return = app->state;
            app->debug_return_t = app->state_t;
            enter_state(app, APP_DEBUG);
            renderer_set_debug_bounds(r, 1);
            audio_manager_play_sfx(audio, SFX_CLICK);
            return;
        }
        if (app->state != APP_MENU) app->konami_index = 0;

        if (app->state == APP_DEBUG) {
            if (IsKeyPressed(KEY_ESCAPE)) {
                renderer_set_debug_bounds(r, 0);
                app->state = app->debug_return;
                app->state_t = app->debug_return_t;
            } else if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_DOWN)) {
                app->debug_sfx_selection += IsKeyPressed(KEY_DOWN) ? 1 : -1;
                if (app->debug_sfx_selection < 0) app->debug_sfx_selection = SFX_COUNT - 1;
                if (app->debug_sfx_selection >= SFX_COUNT) app->debug_sfx_selection = 0;
                audio_manager_play_sfx(audio, SFX_CLICK);
            } else if (key_enter_pressed()) {
                audio_manager_play_sfx(audio, (GameSfx)app->debug_sfx_selection);
            } else if (IsKeyPressed(KEY_V)) renderer_crowd_mood(r, CROWD_MIRANDO);
            else if (IsKeyPressed(KEY_B)) renderer_crowd_mood(r, CROWD_ESPECTANTE);
            else if (IsKeyPressed(KEY_X)) renderer_crowd_mood(r, CROWD_APLAUSO);
            else if (IsKeyPressed(KEY_C)) renderer_crowd_mood(r, CROWD_CELEBRACION);
            else if (IsKeyPressed(KEY_ONE)) cam_set_shot(&r->cam, SHOT_OVERVIEW);
            else if (IsKeyPressed(KEY_TWO)) cam_set_shot(&r->cam, SHOT_PACK);
            else if (IsKeyPressed(KEY_THREE)) cam_set_shot(&r->cam, SHOT_LANE);
            else if (IsKeyPressed(KEY_FOUR)) cam_set_shot(&r->cam, SHOT_FINISH);
            else if (IsKeyPressed(KEY_FIVE)) cam_set_shot(&r->cam, SHOT_TRACKING);
            else if (IsKeyPressed(KEY_S)) cam_shake(&r->cam, 0.8f);
            else if (IsKeyPressed(KEY_COMMA)) r->cam.yaw_offset -= 15.0f;
            else if (IsKeyPressed(KEY_PERIOD)) r->cam.yaw_offset += 15.0f;
            if (app->state != old_state) audio_state_enter(app, r, audio, app->state);
            return;
        }

        if (app->state == APP_PAUSED) {
            if (IsKeyPressed(KEY_ESCAPE)) {
                app->state = app->paused_from;
                app->state_t = app->debug_return_t;
            } else if (IsKeyPressed(KEY_M)) {
                enter_state(app, APP_MENU);
            }
            if (app->state != old_state) audio_state_enter(app, r, audio, app->state);
            return;
        }

        if (app->state == APP_MENU) {
            if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_DOWN)) {
                app->menu_selection += IsKeyPressed(KEY_DOWN) ? 1 : -1;
                if (app->menu_selection < 0) app->menu_selection = 2;
                if (app->menu_selection > 2) app->menu_selection = 0;
                audio_manager_play_sfx(audio, SFX_CLICK);
            }
            if (key_enter_pressed()) {
                audio_manager_play_sfx(audio, SFX_CLICK);
                if (app->menu_selection == 2) {
                    enter_state(app, APP_CUSTOM);
                } else {
                    set_game_mode(app, app->menu_selection == 1 ? MODE_REAL : MODE_LOGIC);
                    app->pista = PISTA_NORMAL_CM;
                    reset_race(app);
                    enter_state(app, APP_INTRO);
                }
            }
        } else if (app->state == APP_CUSTOM) {
            if (IsKeyPressed(KEY_LEFT_BRACKET) || IsKeyPressed(KEY_RIGHT_BRACKET)) {
                app->pista += IsKeyPressed(KEY_RIGHT_BRACKET) ? 25.0f : -25.0f;
                if (app->pista < PISTA_CUSTOM_MIN_CM) app->pista = PISTA_CUSTOM_MIN_CM;
                if (app->pista > PISTA_CUSTOM_MAX_CM) app->pista = PISTA_CUSTOM_MAX_CM;
                renderer_set_track_length(r, app->pista);
                audio_manager_play_sfx(audio, SFX_CLICK);
            }
            if (IsKeyPressed(KEY_R)) {
                set_game_mode(app, app->real_mode ? MODE_LOGIC : MODE_REAL);
                audio_manager_play_sfx(audio, SFX_CLICK);
            }
            if (key_enter_pressed()) {
                audio_manager_play_sfx(audio, SFX_CLICK);
                reset_race(app);
                enter_state(app, APP_INTRO);
            }
            if (IsKeyPressed(KEY_ESCAPE)) enter_state(app, APP_MENU);
        } else if (IsKeyPressed(KEY_ESCAPE)) {
            if (app->state == APP_FINAL) enter_state(app, APP_MENU);
            else {
                app->paused_from = app->state;
                app->debug_return_t = app->state_t;
                enter_state(app, APP_PAUSED);
            }
        } else if (app->state == APP_INTRO &&
                   (IsKeyPressed(KEY_SPACE) || key_enter_pressed())) {
            enter_state(app, APP_COUNTDOWN);
        } else if (app->state == APP_PODIUM &&
                   (IsKeyPressed(KEY_SPACE) || key_enter_pressed())) {
            audio_manager_play_sfx(audio, SFX_CLICK);
            enter_state(app, APP_FINAL);
        } else if (app->state == APP_FINAL &&
                   (key_enter_pressed() || IsKeyPressed(KEY_N))) {
            audio_manager_play_sfx(audio, SFX_CLICK);
            reset_race(app);
            enter_state(app, APP_INTRO);
        } else if (IsKeyPressed(KEY_SPACE)) {
            if (app->state == APP_GOBLIN_ROLL)
                app->state_t = app->pacing.roll_windup - 0.001f;
            else
                app->state_t += 100.0f;
        }

        if (app->state != old_state) audio_state_enter(app, r, audio, app->state);
    }

int main(int argc, char **argv)
{
    const char *capture_path = NULL;
    int capture_shot = 1, capture_rolls = 0, capture_frames = 0;
    float capture_pista = 0.0f;
    int capture_mood = 0;
    float capture_yaw = 0.0f;
    int modo_galeria = 0, galeria_zona = 1;
    Galeria G;
    Renderer R;
    App app;
    AudioManager audio;
    int menu_scene;

    memset(&app, 0, sizeof app);
    app.state = APP_MENU;
    app.paused_from = APP_MENU;
    app.debug_return = APP_MENU;
    set_game_mode(&app, MODE_LOGIC);
    app.pista = PISTA_NORMAL_CM;
    init_menu_race(&app);

    if (argc > 2 && strcmp(argv[1], "--capture") == 0) {
        capture_path = argv[2];
        if (argc > 3) capture_shot = atoi(argv[3]);
        if (argc > 4) capture_rolls = atoi(argv[4]);
        if (argc > 5) capture_pista = (float)atof(argv[5]);
        if (argc > 6) capture_mood = atoi(argv[6]);
        if (argc > 7) capture_yaw = (float)atof(argv[7]);
    }
    if (argc > 2 && strcmp(argv[1], "--galeria") == 0) {
        capture_path = argv[2];
        modo_galeria = 1;
        if (argc > 3) galeria_zona = atoi(argv[3]);
    }

    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(1280, 720, "La Gran Carrera de Caracoles");
    SetExitKey(KEY_NULL);
    SetWindowMinSize(640, 360);
    SetTargetFPS(60);
    audio_manager_init(&audio);

    race_init(&app.race, seed_from_clock());
    if (capture_path) {
        int i;
        race_init(&app.race, 20261201123456ULL);
        for (i = 0; i < capture_rolls; i++) race_roll_next(&app.race, NULL);
        if (capture_pista >= PISTA_CUSTOM_MIN_CM) app.pista = capture_pista;
    }

    renderer_init(&R, app.pista);
    galeria_init(&G);
    if (!capture_path) audio_state_enter(&app, &R, &audio, APP_MENU);
    if (modo_galeria) galeria_ir_a(&G, galeria_zona);
    if (modo_galeria && capture_path) G.captura = capture_path;
    if (capture_path) {
        cam_set_shot(&R.cam, (ShotId)(capture_shot - 1));
        R.cam.yaw_offset = capture_yaw;
        if (capture_mood > 0 && capture_mood < CROWD_COUNT) {
            renderer_crowd_mood(&R, (CrowdMood)capture_mood);
            R.crowd.mood_t = 99.0f;
        }
        if (race_finished(&app.race)) {
            ranking_from_race(&app.race, &app.ranking);
            app.ranking_ready = 1;
            enter_state(&app, APP_FINAL);
        } else {
            enter_state(&app, APP_ROUND_SUMMARY);
        }
    }

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        AppState old_state;
        const Race *visual_race;
        if (dt > 0.05f) dt = 0.05f;

        if (app.debug_unlocked && IsKeyPressed(KEY_G)) modo_galeria = !modo_galeria;
        if (modo_galeria) {
            if (IsKeyPressed(KEY_ESCAPE)) {
                modo_galeria = 0;
                continue;
            }
            galeria_update(&G, &R, dt);
            galeria_draw(&G, &R);
            if (G.terminado) break;
            audio_manager_update(&audio);
            continue;
        }

        handle_app_input(&app, &R, &audio);
        if (!capture_path) {
            old_state = app.state;
            update_app(&app, &R, &audio, dt);
            if (app.state != old_state)
                audio_state_enter(&app, &R, &audio, app.state);
        }
        if (app.state == APP_FINAL && !app.final_tada_played && app.state_t >= 0.7f) {
            audio_manager_play_sfx(&audio, SFX_DIPLOMA);
            app.final_tada_played = 1;
        }

        menu_scene = app.state == APP_MENU || app.state == APP_CUSTOM ||
                     (app.state == APP_DEBUG &&
                      (app.debug_return == APP_MENU || app.debug_return == APP_CUSTOM));
        if (menu_scene) update_menu_race(&app, dt);
        visual_race = menu_scene ? &app.menu_race : &app.race;
        renderer_update(&R, visual_race, dt);
        audio_manager_update(&audio);

        BeginDrawing();
            ClearBackground(BLACK);
            renderer_draw_frame(&R);

            switch (app.state) {
            case APP_MENU: draw_menu(&app); break;
            case APP_CUSTOM: draw_custom(&app); break;
            case APP_INTRO: draw_intro(&app); break;
            case APP_COUNTDOWN: draw_countdown(&app); break;
            case APP_ROUND_START:
                if (app.real_mode) draw_real_hud(&app);
                else draw_round_start(&app);
                break;
            case APP_GOBLIN_ROLL:
                if (app.real_mode) draw_real_hud(&app);
                else draw_goblin_windup(&app);
                break;
            case APP_RESULT_REVEAL:
                if (app.real_mode) draw_real_hud(&app);
                else draw_reveal(&app);
                break;
            case APP_ROUND_SUMMARY:
                if (app.real_mode) draw_real_hud(&app);
                else draw_round_summary(&app);
                break;
            case APP_RANKING:
                if (app.real_mode)
                    draw_centered("CARRERA TERMINADA", 86, 28,
                                  (Color){ 255, 224, 145, 255 });
                else draw_ranking(&app);
                break;
            case APP_PODIUM: draw_podium(&app); break;
            case APP_FINAL: draw_final(&app); break;
            case APP_PAUSED: break;
            case APP_DEBUG: draw_debug_menu(&app); break;
            }

            if (app.state == APP_PAUSED) draw_pause();

            if (capture_path && ++capture_frames == 150) {
                rlDrawRenderBatchActive();
                Image im = LoadImageFromScreen();
                ExportImage(im, capture_path);
                UnloadImage(im);
                break;
            }
        EndDrawing();
    }

    renderer_unload(&R);
    audio_manager_unload(&audio);
    CloseWindow();
    return 0;
}
