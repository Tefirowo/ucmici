/*
 * camera.h - Camara cinematografica (lateral, ligeramente elevada).
 *
 * Funcionamiento: cada "plano" (ShotId) calcula una pose OBJETIVO
 * (posicion, punto de mira, fov). Los cambios de plano son cortes; el
 * seguimiento dentro de cada plano conserva un suavizado corto.
 * Encima se suman: respiracion sutil (idle) y temblor (cam_shake).
 *
 * La camara solo LEE datos (hoja, posicion de caracoles). No toca la logica.
 * La interfaz 2D se dibuja aparte, por eso siempre es legible.
 */
#ifndef RENDERING_CAMERA_H
#define RENDERING_CAMERA_H

#include "raylib.h"
#include "rendering/leaf.h"

typedef enum {
    SHOT_OVERVIEW = 0,   /* toda la hoja, los 5 carriles               */
    SHOT_PACK,           /* de la salida al lider, con zoom dinamico   */
    SHOT_LANE,           /* acercamiento a un carril                   */
    SHOT_FINISH,         /* la linea de meta                           */
    SHOT_START,          /* camara baja junto a la salida               */
    SHOT_TRACKING,       /* seguimiento cercano al caracol activo       */
    SHOT_PODIUM,         /* escenario independiente                     */
    SHOT_COUNT
} ShotId;

typedef struct {
    ShotId  shot;
    Vector3 pos, target;      /* pose actual (suavizada)  */
    float   fov;
    Vector3 g_pos, g_target;  /* pose objetivo            */
    float   g_fov;
    int     cut_pending;
    float   time;
    float   trauma;           /* 0..1, decae solo         */
    float   focus_x;          /* usado por PACK y LANE    */
    float   focus_back_x;     /* extremo trasero del grupo en PACK */
    float   focus_z;          /* seguimiento lateral entre carriles */
    int     focus_lane;       /* usado por LANE           */
    float   yaw_offset;       /* grados extra alrededor del objetivo (modo tester) */
} CameraRig;

void     cam_init(CameraRig *c, const Leaf *leaf, float aspect);
void     cam_set_shot(CameraRig *c, ShotId s);
void     cam_set_shot_smooth(CameraRig *c, ShotId s);
/* focus_x: lider; focus_back_x: rezagado para el encuadre del peloton; lane: objetivo cercano */
void     cam_update(CameraRig *c, const Leaf *leaf, float aspect,
                    float focus_x, float focus_back_x, int focus_lane, float dt);
void     cam_shake(CameraRig *c, float amount);   /* amount 0..1 */
Camera3D cam_get(const CameraRig *c);
const char *cam_shot_name(ShotId s);

#endif
