#include "rendering/snail_actor.h"
#include "rendering/placeholders.h"
#include "rendering/palette.h"
#include "rendering/sprite_config.h"
#include "race/snail.h"
#include "core/assets.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static const char *ORIENT_DIRS[ORIENT_COUNT][2] = {
    { "frente", "frente" }, { "derecha", "derecha" }, { "atras", "detras" }
};
static const char *ESTADO_NAMES[ESTADO_COUNT] = { "normal", "esfuerzo", "cansado" };

const char *snail_state_name(SnailState s)
{
    return (s >= 0 && s < ESTADO_COUNT) ? ESTADO_NAMES[s] : "?";
}

/* Carga <dir>/<estado>_<n>.png (n = 0..) para una carpeta ya resuelta. */
static int load_frames(SnailActor *a, SnailOrient o, SnailState e, const char *dir_rel)
{
    int n = 0;
    while (n < SNAIL_MAX_FRAMES) {
        SpriteTex t = sprite_load_png(assets_path("%s/%s_%d.png", dir_rel, ESTADO_NAMES[e], n));
        if (!t.valido) break;
        a->frames[o][e][n++] = t;
    }
    a->n_frames[o][e] = n;
    return n;
}

static int total_frames(const SnailActor *a)
{
    int o, e, t = 0;
    for (o = 0; o < ORIENT_COUNT; o++)
        for (e = 0; e < ESTADO_COUNT; e++) t += a->n_frames[o][e];
    return t;
}

/* Carga un "personaje" desde assets/caracoles/<carpeta>/ . Devuelve cuantos PNG hallo. */
static int load_from_folder(SnailActor *a, const char *carpeta)
{
    char dir[256];
    int o, e, v;

    for (o = 0; o < ORIENT_COUNT; o++) {
        for (v = 0; v < 2; v++) {           /* "atras" o "detras" */
            snprintf(dir, sizeof dir, "caracoles/%s/%s", carpeta, ORIENT_DIRS[o][v]);
            if (!assets_dir_exists("%s", dir)) continue;
            for (e = 0; e < ESTADO_COUNT; e++)
                if (a->n_frames[o][e] == 0)
                    load_frames(a, (SnailOrient)o, (SnailState)e, dir);
        }
    }
    /* PNG sueltos en la carpeta (sin subcarpetas): valen como "derecha" */
    snprintf(dir, sizeof dir, "caracoles/%s", carpeta);
    for (e = 0; e < ESTADO_COUNT; e++)
        if (a->n_frames[ORIENT_DERECHA][e] == 0)
            load_frames(a, ORIENT_DERECHA, (SnailState)e, dir);
    return total_frames(a);
}

void snail_actor_load(SnailActor *a, int id)
{
    const SnailInfo *info = snail_info(id);
    memset(a, 0, sizeof *a);
    a->estado = ESTADO_NORMAL;

    if (info != NULL && load_from_folder(a, info->carpeta_assets) > 0) {
        TraceLog(LOG_INFO, "CARACOL %s: arte propio (%d PNG)", info->carpeta_assets, total_frames(a));
        return;
    }
    if (load_from_folder(a, "test") > 0) {
        a->desde_test = 1;
        TraceLog(LOG_INFO, "CARACOL %s: usando assets/caracoles/test", info ? info->carpeta_assets : "?");
        return;
    }
    {
        Color c = info ? (Color){ info->rgb[0], info->rgb[1], info->rgb[2], 255 } : GRAY;
        a->frames[ORIENT_DERECHA][ESTADO_NORMAL][0] = sprite_from_image(placeholder_snail_image(c), 1);
        a->n_frames[ORIENT_DERECHA][ESTADO_NORMAL] = 1;
        a->es_placeholder = 1;
    }
}

void snail_actor_unload(SnailActor *a)
{
    int o, e, f;
    for (o = 0; o < ORIENT_COUNT; o++)
        for (e = 0; e < ESTADO_COUNT; e++)
            for (f = 0; f < a->n_frames[o][e]; f++) sprite_unload(&a->frames[o][e][f]);
    memset(a, 0, sizeof *a);
}

void snail_actor_set_state(SnailActor *a, SnailState s, float seconds)
{
    a->estado = s;
    a->estado_restante = seconds;
}

void snail_actor_update(SnailActor *a, float dt, float velocidad_cm_s)
{
    a->velocidad = velocidad_cm_s;
    a->anim_t += dt * (velocidad_cm_s > 0.5f ? SPRITE_FPS_MOVIMIENTO : SPRITE_FPS_REPOSO);
    if (a->estado_restante > 0.0f) {
        a->estado_restante -= dt;
        if (a->estado_restante <= 0.0f) { a->estado = ESTADO_NORMAL; a->estado_restante = 0.0f; }
    }
}

/* Aplica los respaldos y devuelve el fotograma `cuadro` (o NULL). */
static const SpriteTex *pick_idx(const SnailActor *a, SnailOrient o, SnailState e, int cuadro)
{
    SnailOrient oo[3];
    SnailState  ee[2];
    int i, j, idx;
    oo[0] = o; oo[1] = ORIENT_DERECHA; oo[2] = ORIENT_FRENTE;
    ee[0] = e; ee[1] = ESTADO_NORMAL;
    for (j = 0; j < 2; j++)
        for (i = 0; i < 3; i++) {
            int n = a->n_frames[oo[i]][ee[j]];
            if (n > 0) {
                idx = cuadro % n;
                if (idx < 0) idx += n;
                return &a->frames[oo[i]][ee[j]][idx];
            }
        }
    return NULL;
}

static const SpriteTex *pick(const SnailActor *a, SnailOrient o, SnailState e)
{
    return pick_idx(a, o, e, (int)floorf(a->anim_t));
}

int snail_actor_frames(const SnailActor *a, SnailOrient o, SnailState e)
{
    return a->n_frames[o][e];
}

void snail_actor_queue_fixed(const SnailActor *a, SpriteBatch *b, Vector3 pie,
                             SnailOrient o, int espejo, SnailState e, int cuadro)
{
    const SpriteTex *t = pick_idx(a, o, e, cuadro < 0 ? 0 : cuadro);
    if (t != NULL) sprite_batch_add(b, t, pie, SPRITE_ALTO_CARACOL, espejo, WHITE, 1.0f);
}

static float smooth01(float a, float b, float x)
{
    float t = pal_clampf((x - a) / (b - a), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

/* centro k (cada 90 grados): 0 frente, 1 derecha, 2 atras, 3 izquierda (= derecha espejada) */
static void center_to_view(int k, SnailOrient *o, int *espejo)
{
    k = ((k % 4) + 4) % 4;
    *espejo = 0;
    switch (k) {
    case 0:  *o = ORIENT_FRENTE;  break;
    case 1:  *o = ORIENT_DERECHA; break;
    case 2:  *o = ORIENT_ATRAS;   break;
    default: *o = ORIENT_DERECHA; *espejo = 1; break;
    }
}

void snail_actor_queue(const SnailActor *a, SpriteBatch *b, Camera3D cam, Vector3 pie)
{
    /* El caracol mira hacia +X. phi = direccion de la camara respecto a el:
     *   0 deg -> la camara esta delante (ve el FRENTE); 90 -> de lado (DERECHA);
     *   180 -> detras; -90 -> del otro lado (IZQUIERDA = derecha espejada). */
    float phi = atan2f(cam.position.z - pie.z, cam.position.x - pie.x) * 57.29578f;
    float t = phi / 90.0f;
    int k0 = (int)floorf(t);
    float wb = smooth01(0.5f - 0.18f, 0.5f + 0.18f, t - (float)k0);   /* mezcla en los limites */
    SnailOrient o0, o1;
    int m0, m1;
    const SpriteTex *s0, *s1;

    center_to_view(k0, &o0, &m0);
    center_to_view(k0 + 1, &o1, &m1);
    s0 = pick(a, o0, a->estado);
    s1 = pick(a, o1, a->estado);
    if (s0 == NULL) return;

    /* Si ambas vistas son el mismo archivo (respaldo), no hay nada que mezclar */
    if (s1 == NULL || (s0 == s1 && m0 == m1) || wb < 0.02f) {
        sprite_batch_add(b, s0, pie, SPRITE_ALTO_CARACOL, m0, WHITE, 1.0f);
    } else if (wb > 0.98f) {
        sprite_batch_add(b, s1, pie, SPRITE_ALTO_CARACOL, m1, WHITE, 1.0f);
    } else {
        sprite_batch_add(b, s0, pie, SPRITE_ALTO_CARACOL, m0, WHITE, 1.0f - wb);
        sprite_batch_add(b, s1, pie, SPRITE_ALTO_CARACOL, m1, WHITE, wb);
    }
}
