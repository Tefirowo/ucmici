/*
 * leaf.h - La Gran Hoja de Roble: malla 3D, pista, carriles y marcas.
 *
 * MAPEO DISTANCIA -> MUNDO (importante, ver config.h):
 *   1 cm de carrera = LEAF_CM_TO_WORLD unidades de mundo.
 *   leaf_x_for_cm(cm) convierte los centimetros calculados por race.c en
 *   la coordenada X del mundo. La longitud de la pista (pista_cm) SOLO
 *   cambia la escala visual de la hoja: jamas se usa para modificar
 *   distancias. Con pista_cm = 100 y avance maximo 50 cm, ningun caracol
 *   llega a la meta fisica; es correcto segun el PDF.
 *
 * Ejes: X = direccion de la carrera (salida a la izquierda, meta a la
 * derecha), Y = arriba, Z = profundidad (carril 0 lejos, carril 4 cerca).
 */
#ifndef RENDERING_LEAF_H
#define RENDERING_LEAF_H

#include "raylib.h"
#include "config.h"

#define LEAF_CM_TO_WORLD 0.1f
#define LEAF_LANE_WIDTH  1.3f
#define LEAF_MAX_BUMPS   18

typedef struct { float x, z, radio, altura; } LeafBump;

typedef struct {
    float pista_cm;
    float track_len;     /* unidades de mundo (pista_cm * LEAF_CM_TO_WORLD) */
    float x_start;       /* linea de salida */
    float x_finish;      /* linea de meta   */
    float half_len;      /* semilargo de la hoja (incluye margenes)         */
    float wmax;          /* semiancho maximo de la hoja                     */
    float lane_w;
    LeafBump bumps[LEAF_MAX_BUMPS];
    int      n_bumps;
    Mesh     body;       /* hoja + borde                                    */
    Mesh     paint;      /* carriles, lineas, salida y meta (pintura)       */
    Material mat;
    int      ready;
} Leaf;

/* Requiere ventana abierta (sube mallas a la GPU). */
void  leaf_init(Leaf *l, float pista_cm);
void  leaf_unload(Leaf *l);

float leaf_half_width(const Leaf *l, float x);
float leaf_height(const Leaf *l, float x, float z);
float leaf_x_for_cm(const Leaf *l, float cm);
float leaf_lane_z(const Leaf *l, int lane);

void  leaf_draw(const Leaf *l);                          /* opaco */
void  leaf_draw_finish_glow(const Leaf *l, float time);  /* aditivo, dibujar al final */

#endif
