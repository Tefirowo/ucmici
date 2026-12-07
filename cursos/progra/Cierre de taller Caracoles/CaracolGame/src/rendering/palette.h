/*
 * palette.h - Paleta y utilidades de color del juego.
 *
 * ESTILO (decision de arte): "indie de bosque en pixeles".
 *  - Colores terrosos y desaturados (salvia, ocre, terracota), nada de
 *    neones ni degradados morados.
 *  - El 3D se dibuja a baja resolucion y se amplia con filtro de punto
 *    (ver renderer.c): da el aspecto de pixeles gruesos y combina con
 *    los sprites 2D que dibujes tu.
 *  - Todo lo "decorativo" usa un generador aleatorio con semilla FIJA,
 *    asi el bosque siempre se ve igual y NO toca el RNG de la carrera.
 * Para cambiar el look del juego, edita SOLO este archivo.
 */
#ifndef RENDERING_PALETTE_H
#define RENDERING_PALETTE_H

#include "raylib.h"

/* Cielo / niebla */
#define PAL_SKY_TOP      ((Color){ 126, 163, 150, 255 })
#define PAL_SKY_BOTTOM   ((Color){ 233, 214, 160, 255 })
#define PAL_FOG          ((Color){ 190, 200, 160, 255 })
#define PAL_SUN          ((Color){ 255, 238, 176, 255 })

/* Hoja */
#define PAL_LEAF_DARK    ((Color){  70, 104,  52, 255 })
#define PAL_LEAF_LIGHT   ((Color){ 122, 153,  72, 255 })
#define PAL_LEAF_VEIN    ((Color){ 168, 184, 104, 255 })
#define PAL_LEAF_EDGE    ((Color){ 150, 140,  64, 255 })
#define PAL_LANE_A       ((Color){ 126, 158,  80, 255 })
#define PAL_LANE_B       ((Color){ 112, 146,  72, 255 })
#define PAL_CHALK        ((Color){ 236, 228, 198, 255 })
#define PAL_CHECK_DARK   ((Color){  44,  38,  34, 255 })

/* Madera / corteza / plantas */
#define PAL_WOOD_A       ((Color){ 122,  86,  56, 255 })
#define PAL_WOOD_B       ((Color){ 141, 106,  69, 255 })
#define PAL_WOOD_C       ((Color){  94,  68,  48, 255 })
#define PAL_BARK         ((Color){  72,  60,  50, 255 })
#define PAL_MOSS         ((Color){  96, 124,  62, 255 })
#define PAL_BUSH_A       ((Color){  58,  88,  54, 255 })
#define PAL_BUSH_B       ((Color){  76, 104,  58, 255 })
#define PAL_FERN         ((Color){  38,  60,  46, 255 })
#define PAL_GRASS_A      ((Color){  96, 134,  60, 255 })
#define PAL_GRASS_B      ((Color){ 128, 156,  70, 255 })

/* Flores y hongos (ocre, terracota, crema, violeta apagado) */
#define PAL_FLOWER_A     ((Color){ 232, 163,  61, 255 })
#define PAL_FLOWER_B     ((Color){ 200,  85,  61, 255 })
#define PAL_FLOWER_C     ((Color){ 230, 214, 160, 255 })
#define PAL_FLOWER_D     ((Color){ 122,  95, 160, 255 })
#define PAL_MUSH_CAP     ((Color){ 184,  68,  47, 255 })
#define PAL_MUSH_STEM    ((Color){ 228, 218, 190, 255 })

/* Colores de torso para los gnomos de las gradas (reemplazan el magenta) */
#define PAL_TORSOS_COUNT 10
static const Color PAL_TORSOS[PAL_TORSOS_COUNT] = {
    { 255, 142,  40, 255 },   /* naranja     */
    { 245,  72,  58, 255 },   /* coral       */
    { 255, 224, 105, 255 },   /* amarillo    */
    { 174, 105, 225, 255 },   /* violeta     */
    {  40, 205, 185, 255 },   /* turquesa    */
    {  65, 150, 245, 255 },   /* azul        */
    { 255, 190,  45, 255 },   /* dorado      */
    { 145, 210,  65, 255 },   /* lima        */
    { 245,  95, 165, 255 },   /* rosa        */
    { 180, 115,  65, 255 }    /* canela      */
};

/* Rocio y luz */
#define PAL_DEW          ((Color){ 215, 239, 230, 150 })
#define PAL_GLOW_GOLD    ((Color){ 255, 214, 110, 255 })

static inline float pal_clampf(float v, float lo, float hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

static inline Color pal_lerp(Color a, Color b, float t)
{
    t = pal_clampf(t, 0.0f, 1.0f);
    return (Color){
        (unsigned char)(a.r + (b.r - a.r) * t),
        (unsigned char)(a.g + (b.g - a.g) * t),
        (unsigned char)(a.b + (b.b - a.b) * t),
        (unsigned char)(a.a + (b.a - a.a) * t)
    };
}

/* Multiplica el brillo (k<1 oscurece, k>1 aclara). */
static inline Color pal_shade(Color c, float k)
{
    float r = c.r * k, g = c.g * k, b = c.b * k;
    return (Color){
        (unsigned char)pal_clampf(r, 0, 255),
        (unsigned char)pal_clampf(g, 0, 255),
        (unsigned char)pal_clampf(b, 0, 255), c.a
    };
}

/* Niebla por distancia: mezcla con PAL_FOG entre `start` y `end`. */
static inline Color pal_fog(Color c, float dist, float start, float end)
{
    float t = pal_clampf((dist - start) / (end - start), 0.0f, 1.0f) * 0.88f;
    return pal_lerp(c, PAL_FOG, t);
}

#endif
