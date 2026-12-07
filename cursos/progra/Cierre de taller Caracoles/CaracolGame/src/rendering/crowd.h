/*
 * crowd.h - Publico de las gradas: gnomos sentados que reaccionan.
 *
 * Los gnomos aparecen en los asientos que reserva environment.c (env->slots).
 * Cada uno tiene una variante de dibujo y un color de torso fijos (sacados
 * de un generador decorativo con semilla fija, NUNCA del RNG de la carrera).
 *
 * Estados (se cambian con crowd_set_mood, p. ej. desde la maquina de estados):
 *   MIRANDO      pose "mirando", respiracion suave
 *   ESPECTANTE   pose "espectante" (cuando alguien esta por ganar)
 *   APLAUSO      alternan ap1/ap2 sentados
 *   CELEBRACION  mitad aplaude, mitad de pie y saltando
 * Al cambiar de estado cada gnomo reacciona con un pequeno retraso propio
 * para que no se mueva todo a la vez.
 */
#ifndef RENDERING_CROWD_H
#define RENDERING_CROWD_H

#include "raylib.h"
#include "rendering/environment.h"
#include "rendering/gnomes.h"
#include "rendering/sprites.h"

typedef enum { CROWD_MIRANDO = 0, CROWD_ESPECTANTE, CROWD_APLAUSO, CROWD_CELEBRACION, CROWD_COUNT } CrowdMood;

typedef struct {
    Vector3 pos;
    int     variante;
    int     color_idx;
    float   fase;       /* 0..1 */
    float   vel;        /* 0..1 */
    float   retraso;    /* s */
    float   escala;
    int     estilo;     /* 0 aplaude, 1 salta */
} Spectator;

typedef struct {
    Spectator s[ENV_MAX_SLOTS];
    int       n;
    CrowdMood mood, mood_prev;
    float     mood_t;   /* s desde el ultimo cambio */
    float     t;
} Crowd;

void crowd_init(Crowd *c, const Environment *env, int n_variantes);
void crowd_set_mood(Crowd *c, CrowdMood m);
void crowd_update(Crowd *c, float dt);
void crowd_queue(const Crowd *c, SpriteBatch *b, const GnomeSet *set);
const char *crowd_mood_name(CrowdMood m);

#endif
