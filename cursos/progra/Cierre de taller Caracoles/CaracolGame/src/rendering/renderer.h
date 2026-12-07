/*
 * renderer.h - Dibuja la escena 3D a baja resolucion y la amplia.
 *
 * Flujo por fotograma (main.c):
 *     renderer_update(&R, &race, dt);   // camara, viento, animaciones
 *     BeginDrawing();
 *       renderer_draw_frame(&R);        // mundo pixelado + sprites nitidos + vineta/grano
 *       ... interfaz 2D a resolucion nativa (siempre legible) ...
 *     EndDrawing();
 *
 * Dentro de renderer_draw_frame hay DOS pases:
 *   1. MUNDO (hoja, bosque, sombras): se dibuja a baja resolucion y se amplia
 *      con filtro de punto (look pixelado).
 *   2. SPRITES (caracoles, duendes, publico): se dibujan a resolucion nativa
 *      para conservar la calidad del arte (hasta 512x512). Primero se rellena
 *      el buffer de profundidad con el mundo (sin color) para que objetos del
 *      mundo puedan tapar a los sprites. Luego se aplican vineta y grano.
 *
 * El renderer SOLO LEE la carrera (puntero const): no puede alterarla.
 * Los controles de animacion (renderer_snail_state, renderer_gnome_pose,
 * renderer_crowd_mood) son puramente visuales.
 */
#ifndef RENDERING_RENDERER_H
#define RENDERING_RENDERER_H

#include <stdint.h>

#include "raylib.h"
#include "config.h"
#include "race/race.h"
#include "race/ranking.h"
#include "rendering/leaf.h"
#include "rendering/environment.h"
#include "rendering/camera.h"
#include "rendering/sprites.h"
#include "rendering/snail_actor.h"
#include "rendering/gnomes.h"
#include "rendering/crowd.h"

#define RENDERER_CONFETTI_MAX 96

typedef struct {
    Vector2 pos, velocity;
    float life;
    float angle, spin;
    float width, height;
    Color color;
} ConfettiParticle;

typedef struct {
    RenderTexture2D rt;
    int   pixel_scale;                /* cada pixel interno ocupa NxN pixeles de pantalla */
    int   iw, ih;                     /* tamano interno                                   */
    int   win_w, win_h;
    Texture2D vignette, grain;
    SpriteBatch batch;
    SnailActor  snail[NUM_CARACOLES];
    GnomeSet    set_carrera, set_gradas;
    RaceGnome   racer[NUM_CARACOLES];
    Crowd       crowd, podium_crowd;
    Leaf        leaf;
    Environment env;
    CameraRig   cam;
    float time;
    float shown_cm[NUM_CARACOLES];    /* posicion visual suavizada (cm) */
    int   leader_lane;
    int   podium_active;
    int   podium_visible;
    int   podium_ids[NUM_CARACOLES];
    float podium_time;
    ConfettiParticle confetti[RENDERER_CONFETTI_MAX];
    int   confetti_count;
} Renderer;

void renderer_init(Renderer *r, float pista_cm);
void renderer_unload(Renderer *r);
/* Reconstruye la hoja con otra longitud visual (modo personalizado). */
void renderer_set_track_length(Renderer *r, float pista_cm);
void renderer_update(Renderer *r, const Race *race, float dt);
void renderer_draw_frame(Renderer *r);

/* --- Controles de animacion (solo visual; la logica los llamara en la Etapa 5) --- */
void renderer_snail_state(Renderer *r, int caracol, SnailState s, float segundos);
void renderer_gnome_pose(Renderer *r, int caracol, CarreraPose p, float segundos);
void renderer_crowd_mood(Renderer *r, CrowdMood m);
void renderer_set_debug_bounds(Renderer *r, int enabled);
void renderer_show_podium(Renderer *r, const Ranking *ranking, int visible);
void renderer_clear_podium(Renderer *r);
void renderer_confetti_burst(Renderer *r, uint64_t seed);

#endif
