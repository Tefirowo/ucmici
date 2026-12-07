/*
 * snail_actor.h - Sprites y animacion de UN caracol.
 *
 * ARCHIVOS (todo en espanol):
 *   assets/caracoles/<Nombre>/<orientacion>/<estado>_<n>.png
 *     <Nombre>      Turbo, Rayo, Chispa, Bombon, Relampago
 *     <orientacion> frente | derecha | atras      (tambien se acepta "detras")
 *                   "izquierda" NO existe: es la carpeta "derecha" espejada.
 *     <estado>      normal | esfuerzo | cansado
 *     <n>           0, 1, 2... fotogramas de la animacion (cualquier cantidad)
 *   Los colores de los caracoles van DIBUJADOS en el arte: no se recolorean.
 *
 * PRUEBA RAPIDA: un PNG suelto en assets/caracoles/test/normal_0.png (sin
 * subcarpetas) se usa para todos los caracoles que no tengan arte propio,
 * en todas las orientaciones y estados.
 *
 * RESPALDOS (se aplican en este orden, nada falla si falta un archivo):
 *   orientacion faltante -> "derecha";  estado faltante -> "normal";
 *   sin arte propio -> carpeta "test";  sin "test" -> placeholder generado.
 */
#ifndef RENDERING_SNAIL_ACTOR_H
#define RENDERING_SNAIL_ACTOR_H

#include "raylib.h"
#include "rendering/sprites.h"

typedef enum { ORIENT_FRENTE = 0, ORIENT_DERECHA, ORIENT_ATRAS, ORIENT_COUNT } SnailOrient;
typedef enum { ESTADO_NORMAL = 0, ESTADO_ESFUERZO, ESTADO_CANSADO, ESTADO_COUNT } SnailState;

#define SNAIL_MAX_FRAMES 16

typedef struct {
    SpriteTex frames[ORIENT_COUNT][ESTADO_COUNT][SNAIL_MAX_FRAMES];
    int       n_frames[ORIENT_COUNT][ESTADO_COUNT];
    int       desde_test;        /* usa assets/caracoles/test */
    int       es_placeholder;    /* sin ningun PNG */
    /* ---- estado de animacion (solo visual) ---- */
    SnailState estado;
    float      estado_restante;  /* s; 0 = permanente */
    float      anim_t;
    float      velocidad;        /* cm/s visual, acelera la animacion */
} SnailActor;

void snail_actor_load(SnailActor *a, int id);
void snail_actor_unload(SnailActor *a);
/* seconds = 0 -> se queda asi; > 0 -> vuelve a NORMAL al terminar. */
void snail_actor_set_state(SnailActor *a, SnailState s, float seconds);
void snail_actor_update(SnailActor *a, float dt, float velocidad_cm_s);
/* Elige orientacion segun donde esta la camara y mezcla entre dos vecinas. */
void snail_actor_queue(const SnailActor *a, SpriteBatch *b, Camera3D cam, Vector3 pie);
/* Fotogramas propios (0 = se usa un respaldo) y dibujo con orientacion/estado fijos
 * (lo usa la galeria de pruebas; espejo=1 voltea). */
int  snail_actor_frames(const SnailActor *a, SnailOrient o, SnailState e);
void snail_actor_queue_fixed(const SnailActor *a, SpriteBatch *b, Vector3 pie,
                             SnailOrient o, int espejo, SnailState e, int cuadro);
const char *snail_state_name(SnailState s);

#endif
