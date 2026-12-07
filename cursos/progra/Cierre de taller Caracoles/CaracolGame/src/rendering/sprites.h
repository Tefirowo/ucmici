/*
 * sprites.h - Sprites 2D dentro del mundo 3D (estilo DOOM).
 *
 * Reglas:
 *  - El sprite es VERTICAL y solo gira sobre Y para mirar a la camara.
 *  - Se dibujan a resolucion nativa (no pixelados) en un pase aparte, con
 *    prueba de profundidad contra el mundo (ver renderer.c).
 *  - Texturas con alfa premultiplicado + mipmaps: bordes limpios, sin
 *    halos ni parpadeo al alejarse.
 *  - Recolor de duendes: cada pixel "magenta" (#ff00ff, tambien sus bordes
 *    suavizados) se reemplaza por el color que se pida. Un solo shader,
 *    sin duplicar texturas. Para NO recolorar se pasa BLANCO.
 */
#ifndef RENDERING_SPRITES_H
#define RENDERING_SPRITES_H

#include "raylib.h"

typedef struct {
    Texture2D tex;
    int       valido;        /* 1 si hay textura cargada                 */
    int       placeholder;   /* 1 si es un reemplazo generado por codigo */
} SpriteTex;

/* Carga un PNG de disco. valido=0 si no existe o falla (no es un error). */
SpriteTex sprite_load_png(const char *ruta);
/* Sube una imagen generada (toma posesion y la libera). */
SpriteTex sprite_from_image(Image img, int placeholder);
void      sprite_unload(SpriteTex *s);

#define SPRITE_BATCH_MAX 1024

typedef struct {
    Texture2D tex;
    Vector3   pie;      /* base centrada */
    float     ancho, alto;
    int       espejo;   /* 1 = voltear horizontalmente */
    Color     color;    /* BLANCO = sin recolor; a = opacidad */
    float     dist;
} SpriteCmd;

typedef struct {
    Shader    shader;
    int       shader_ok;
    int       debug_bounds;
    SpriteCmd cmd[SPRITE_BATCH_MAX];
    int       n;
} SpriteBatch;

void sprite_batch_init(SpriteBatch *b);
void sprite_batch_free(SpriteBatch *b);
void sprite_batch_clear(SpriteBatch *b);
void sprite_batch_set_debug_bounds(SpriteBatch *b, int enabled);
/* Ancho = alto * proporcion de la textura. */
void sprite_batch_add(SpriteBatch *b, const SpriteTex *t, Vector3 pie, float alto,
                      int espejo, Color recolor, float opacidad);
/* Ordena de lejos a cerca y dibuja. Llamar dentro de BeginMode3D con
 * BLEND_ALPHA_PREMULTIPLY y sin escritura de profundidad (lo hace renderer). */
void sprite_batch_flush(SpriteBatch *b, Camera3D cam);

float sprite_camera_yaw_deg(Camera3D cam, Vector3 pos);

#endif
