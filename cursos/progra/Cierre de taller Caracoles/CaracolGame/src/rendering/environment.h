/*
 * environment.h - Bosque de Hoja Verde: todo lo que rodea la pista.
 *
 * Contiene: troncos y follaje lejanos, arbustos, gradas de madera,
 * rama y peciolo de la hoja, postes de salida y meta con banderines,
 * flores, hongos, helechos, pasto, gotas de rocio y particulas con viento.
 *
 * TODO es decoracion generada con una semilla FIJA (no usa el RNG de la
 * carrera). Para mover o agregar elementos, edita env_init().
 *
 * Gradas -> Etapa 4: env->slots[] ya contiene las posiciones donde
 * pondras a los espectadores (sprites).
 */
#ifndef RENDERING_ENVIRONMENT_H
#define RENDERING_ENVIRONMENT_H

#include "raylib.h"
#include "rendering/leaf.h"

#define ENV_MAX_TRUNKS    9
#define ENV_MAX_CANOPY    26
#define ENV_MAX_BUSHES    26
#define ENV_MAX_FLOWERS   30
#define ENV_MAX_MUSH      10
#define ENV_MAX_GRASS     340
#define ENV_MAX_FERNS     12
#define ENV_MAX_DEW       44
#define ENV_MAX_PARTICLES 170
#define ENV_MAX_PLANKS    900
#define ENV_MAX_POSTS     90
#define ENV_MAX_SLOTS     340

typedef struct { Vector3 pos; float radio, alto; Color color; } EnvBlob;
typedef struct { Vector3 pos, size; float yaw, roll; Color color; } EnvPlank;
typedef struct { Vector3 base; float alto, radio; Color color; } EnvPost;
typedef struct { Vector3 pos; float alto, ancho, fase; Color color; } EnvPlant;
typedef struct { Vector3 pos; float radio, fase; } EnvDew;
typedef struct { Vector3 pos; float fase, vel, rot; int tipo; } EnvParticle; /* 0 polen, 1 hoja, 2 polvo */

typedef struct {
    Vector3 pos;       /* donde se sienta el espectador */
    int     fila;      /* 0 = fila baja */
    int     variante;  /* semilla visual para elegir sprite (Etapa 4) */
} EnvSeatSlot;

typedef struct {
    EnvBlob     trunks[ENV_MAX_TRUNKS];   int n_trunks;
    EnvBlob     canopy[ENV_MAX_CANOPY];   int n_canopy;
    EnvBlob     bushes[ENV_MAX_BUSHES];   int n_bushes;
    EnvPlank    planks[ENV_MAX_PLANKS];   int n_planks;
    EnvPost     posts[ENV_MAX_POSTS];     int n_posts;
    EnvPlant    flowers[ENV_MAX_FLOWERS]; int n_flowers;
    EnvPlant    mush[ENV_MAX_MUSH];       int n_mush;
    EnvPlant    grass[ENV_MAX_GRASS];     int n_grass;
    EnvPlant    ferns[ENV_MAX_FERNS];     int n_ferns;
    EnvDew      dew[ENV_MAX_DEW];         int n_dew;
    EnvParticle part[ENV_MAX_PARTICLES];  int n_part;
    EnvSeatSlot slots[ENV_MAX_SLOTS];     int n_slots;
    float       stand_z0;                 /* z de la primera fila de gradas */
    float       time;
} Environment;

void  env_init(Environment *e, const Leaf *leaf);
void  env_update(Environment *e, const Leaf *leaf, float dt);
/* Viento en un punto: valor aprox. -1..1 (ráfagas lentas + temblor rapido). */
float env_wind(const Environment *e, float x, float z);

void  env_draw_world(const Environment *e, const Leaf *leaf, Vector3 cam_pos);   /* opaco */
void  env_draw_overlay(const Environment *e, const Leaf *leaf, Vector3 cam_pos); /* transparente */

#endif
