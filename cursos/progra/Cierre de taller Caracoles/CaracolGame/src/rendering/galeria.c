#include "rendering/galeria.h"
#include "rendering/palette.h"
#include "rendering/sprite_config.h"
#include "race/snail.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "rlgl.h"

/* ---- Disposicion (unidades de mundo) ---- */
#define COL       1.6f
#define FILA      2.1f
#define A_X0      0.0f      /* caracoles       */
#define B_X0      26.0f     /* duendes carrera */
#define C_X0      37.0f     /* duendes gradas  */
#define LIMITE_X0 (-5.0f)
#define LIMITE_X1 (52.0f)
#define LIMITE_Z0 (-17.0f)
#define LIMITE_Z1 (9.0f)

typedef struct { Vector3 pos; char txt[56]; Color color; int cerca; } Rotulo;
#define MAX_ROTULOS 480

typedef struct { Rotulo r[MAX_ROTULOS]; int n; } Rotulos;

static const Color FONDOS[6] = {
    { 44, 52, 46, 255 }, { 128, 128, 124, 255 }, { 232, 222, 190, 255 },
    { 84, 116, 66, 255 }, { 0, 0, 0, 255 }, { 250, 250, 250, 255 }
};
static const char *FONDO_NOMBRE[6] = { "gris oscuro", "gris medio", "crema", "verde hoja", "negro", "blanco" };

static void rot(Rotulos *R, Vector3 p, Color c, int cerca, const char *fmt, ...)
{
    va_list ap;
    Rotulo *o;
    if (R->n >= MAX_ROTULOS) return;
    o = &R->r[R->n++];
    o->pos = p; o->color = c; o->cerca = cerca;
    va_start(ap, fmt);
    vsnprintf(o->txt, sizeof o->txt, fmt, ap);
    va_end(ap);
}

void galeria_init(Galeria *g)
{
    memset(g, 0, sizeof *g);
    galeria_ir_a(g, 1);
}

void galeria_ir_a(Galeria *g, int zona)
{
    g->pitch = -0.38f; g->yaw = 0.0f;
    switch (zona) {
    case 2:  g->pos = (Vector3){ B_X0 + 2.4f, 4.2f, 6.5f }; break;
    case 3:  g->pos = (Vector3){ C_X0 + 3.2f, 4.2f, 6.5f }; break;
    case 4:  g->pos = (Vector3){ 13.5f, 1.7f, 13.0f }; g->pitch = -0.05f; break;
    default: g->pos = (Vector3){ 10.5f, 6.0f, 10.5f }; break;
    }
}

static Camera3D cam_de(const Galeria *g)
{
    Camera3D c;
    Vector3 d = { sinf(g->yaw) * cosf(g->pitch), sinf(g->pitch), -cosf(g->yaw) * cosf(g->pitch) };
    c.position = g->pos;
    c.target = (Vector3){ g->pos.x + d.x, g->pos.y + d.y, g->pos.z + d.z };
    c.up = (Vector3){ 0, 1, 0 };
    c.fovy = 45.0f;
    c.projection = CAMERA_PERSPECTIVE;
    return c;
}

void galeria_update(Galeria *g, Renderer *r, float dt)
{
    float v = (IsKeyDown(KEY_LEFT_SHIFT) ? 18.0f : 6.0f) * dt;
    int i;
    Vector3 f = { sinf(g->yaw), 0, -cosf(g->yaw) }, d = { cosf(g->yaw), 0, sinf(g->yaw) };

    if (IsKeyDown(KEY_W)) { g->pos.x += f.x * v; g->pos.z += f.z * v; }
    if (IsKeyDown(KEY_S)) { g->pos.x -= f.x * v; g->pos.z -= f.z * v; }
    if (IsKeyDown(KEY_D)) { g->pos.x += d.x * v; g->pos.z += d.z * v; }
    if (IsKeyDown(KEY_A)) { g->pos.x -= d.x * v; g->pos.z -= d.z * v; }
    if (IsKeyDown(KEY_E)) g->pos.y += v;
    if (IsKeyDown(KEY_Q)) g->pos.y -= v;
    if (g->pos.y < 0.3f) g->pos.y = 0.3f;
    if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
        Vector2 m = GetMouseDelta();
        g->yaw += m.x * 0.004f;
        g->pitch -= m.y * 0.004f;
        if (g->pitch > 1.45f) g->pitch = 1.45f;
        if (g->pitch < -1.45f) g->pitch = -1.45f;
    }
    if (GetMouseWheelMove() != 0.0f) {
        Vector3 dir = { sinf(g->yaw) * cosf(g->pitch), sinf(g->pitch), -cosf(g->yaw) * cosf(g->pitch) };
        float w = GetMouseWheelMove() * 1.5f;
        g->pos.x += dir.x * w; g->pos.y += dir.y * w; g->pos.z += dir.z * w;
    }
    for (i = KEY_ONE; i <= KEY_FOUR; i++) if (IsKeyPressed(i)) galeria_ir_a(g, i - KEY_ONE + 1);
    if (IsKeyPressed(KEY_F)) g->fondo = (g->fondo + 1) % 6;
    if (IsKeyPressed(KEY_SPACE)) { g->pausa = !g->pausa; g->cuadro_manual = (int)(g->t * SPRITE_FPS_REPOSO); }
    if (g->pausa) {
        if (IsKeyPressed(KEY_RIGHT_BRACKET)) g->cuadro_manual++;
        if (IsKeyPressed(KEY_LEFT_BRACKET) && g->cuadro_manual > 0) g->cuadro_manual--;
    } else {
        g->t += dt;
    }
    /* la fila AUTO usa los actores del renderer: solo animacion */
    for (i = 0; i < NUM_CARACOLES; i++) snail_actor_update(&r->snail[i], g->pausa ? 0.0f : dt, 0.0f);
}

static int cuadro_actual(const Galeria *g)
{
    return g->pausa ? g->cuadro_manual : (int)(g->t * SPRITE_FPS_REPOSO);
}

static void dibujar_suelo(const Galeria *g)
{
    Color f = FONDOS[g->fondo];
    Color lin = pal_shade(f, f.r > 120 ? 0.82f : 1.35f);
    Color mayor = pal_shade(f, f.r > 120 ? 0.62f : 1.9f);
    int x, z;
    DrawPlane((Vector3){ (LIMITE_X0 + LIMITE_X1) / 2, 0, (LIMITE_Z0 + LIMITE_Z1) / 2 },
              (Vector2){ LIMITE_X1 - LIMITE_X0, LIMITE_Z1 - LIMITE_Z0 }, f);
    for (x = (int)LIMITE_X0; x <= (int)LIMITE_X1; x++)
        DrawLine3D((Vector3){ (float)x, 0.002f, LIMITE_Z0 }, (Vector3){ (float)x, 0.002f, LIMITE_Z1 }, x % 5 == 0 ? mayor : lin);
    for (z = (int)LIMITE_Z0; z <= (int)LIMITE_Z1; z++)
        DrawLine3D((Vector3){ LIMITE_X0, 0.002f, (float)z }, (Vector3){ LIMITE_X1, 0.002f, (float)z }, z % 5 == 0 ? mayor : lin);
}

static void dibujar_escala(Rotulos *R)
{
    Color tinta = { 230, 120, 60, 255 };
    int i;
    float z = 4.0f;
    /* regla en unidades */
    DrawLine3D((Vector3){ 0, 0.01f, z }, (Vector3){ 20, 0.01f, z }, tinta);
    for (i = 0; i <= 20; i++) {
        DrawLine3D((Vector3){ (float)i, 0.01f, z }, (Vector3){ (float)i, i % 5 == 0 ? 0.5f : 0.2f, z }, tinta);
        if (i % 5 == 0) rot(R, (Vector3){ (float)i, 0.62f, z }, tinta, 0, "%d u", i);
    }
    /* carril de referencia: 1.3 de ancho */
    DrawCube((Vector3){ 7.0f, 0.01f, 6.2f }, 6.0f, 0.01f, 1.3f, (Color){ 120, 160, 80, 255 });
    rot(R, (Vector3){ 7.0f, 0.2f, 6.2f }, WHITE, 0, "carril = 1.3 u de ancho");
    /* alturas de referencia (constantes de sprite_config.h) */
    {
        float h[3] = { SPRITE_ALTO_GRADAS, SPRITE_ALTO_CARACOL, SPRITE_ALTO_DUENDE };
        const char *n[3] = { "gradas", "caracol", "duende" };
        for (i = 0; i < 3; i++) {
            float x = 12.0f + (float)i * 2.2f;
            DrawLine3D((Vector3){ x, 0, 6.2f }, (Vector3){ x, h[i], 6.2f }, tinta);
            DrawLine3D((Vector3){ x - 0.25f, h[i], 6.2f }, (Vector3){ x + 0.25f, h[i], 6.2f }, tinta);
            rot(R, (Vector3){ x, h[i] + 0.25f, 6.2f }, tinta, 0, "%s %.2f", n[i], h[i]);
        }
    }
}

void galeria_draw(Galeria *g, Renderer *r)
{
    Camera3D cam = cam_de(g);
    Rotulos R;
    int i, s, c, v, p, cuadro = cuadro_actual(g);
    Color tx = FONDOS[g->fondo].r > 120 ? (Color){ 20, 20, 20, 255 } : (Color){ 235, 235, 225, 255 };
    Color rojo = { 230, 80, 60, 255 };
    static const char *VISTA[4] = { "frente", "derecha", "atras", "izq(espejo)" };
    static const char *POSE_C[RP_COUNT] = { "calculando", "tirando", "feliz", "triste" };
    static const char *POSE_G[GP_COUNT] = { "mirando", "espectante", "depie", "ap1", "ap2" };

    R.n = 0;
    sprite_batch_clear(&r->batch);

    /* ---- ZONA 1: caracoles ---- */
    rot(&R, (Vector3){ A_X0 + 9.5f, 0.1f, 2.0f }, tx, 0, "1 - CARACOLES (3 estados x 4 vistas)");
    for (s = 0; s < ESTADO_COUNT; s++)
        for (c = 0; c < 4; c++) {
            float x = A_X0 + (float)(s * 4 + c) * COL + (float)s * 0.8f;
            rot(&R, (Vector3){ x, 0.0f, 1.0f }, tx, 0, "%s", VISTA[c]);
            if (c == 0) rot(&R, (Vector3){ x + 2.4f, 0.0f, 1.6f }, GOLD, 0, "%s", snail_state_name((SnailState)s));
        }
    for (i = 0; i < NUM_CARACOLES; i++) {
        const SnailActor *a = &r->snail[i];
        float z = -(float)i * FILA;
        rot(&R, (Vector3){ A_X0 - 1.6f, 0.4f, z }, tx, 0, "%s%s", snail_info(i)->carpeta_assets,
            a->desde_test ? " (test)" : (a->es_placeholder ? " (placeholder)" : ""));
        for (s = 0; s < ESTADO_COUNT; s++)
            for (c = 0; c < 4; c++) {
                SnailOrient o = c == 0 ? ORIENT_FRENTE : (c == 2 ? ORIENT_ATRAS : ORIENT_DERECHA);
                float x = A_X0 + (float)(s * 4 + c) * COL + (float)s * 0.8f;
                int n = snail_actor_frames(a, o, (SnailState)s);
                snail_actor_queue_fixed(a, &r->batch, (Vector3){ x, 0.0f, z }, o, c == 3, (SnailState)s, cuadro);
                if (n > 0) rot(&R, (Vector3){ x, -0.01f, z + 0.5f }, tx, 1, "%d fot.", n);
                else       rot(&R, (Vector3){ x, -0.01f, z + 0.5f }, rojo, 1, "resp.");
            }
    }
    {   /* fila AUTO: la vista la decide la camara */
        float z = -(float)NUM_CARACOLES * FILA;
        rot(&R, (Vector3){ A_X0 - 1.6f, 0.4f, z }, GOLD, 0, "AUTO (segun camara)");
        for (i = 0; i < NUM_CARACOLES; i++)
            snail_actor_queue(&r->snail[i], &r->batch, cam, (Vector3){ A_X0 + 1.0f + (float)i * 3.2f, 0.0f, z });
    }

    /* ---- ZONA 2: duendes de carrera ---- */
    rot(&R, (Vector3){ B_X0 + 2.4f, 0.1f, 2.0f }, tx, 0, "2 - DUENDES DE CARRERA");
    for (p = 0; p < RP_COUNT; p++) rot(&R, (Vector3){ B_X0 + (float)p * COL, 0.0f, 1.0f }, tx, 0, "%s", POSE_C[p]);
    for (i = 0; i < NUM_CARACOLES; i++) {
        const GnomeSet *set = &r->set_carrera;
        const GnomeVariant *vv = &set->var[i % set->n_var];
        Color col = { snail_info(i)->rgb[0], snail_info(i)->rgb[1], snail_info(i)->rgb[2], 255 };
        float z = -(float)i * FILA;
        rot(&R, (Vector3){ B_X0 - 1.8f, 0.4f, z }, tx, 0, "%s (var %d)", snail_info(i)->carpeta_assets, (i % set->n_var) + 1);
        for (p = 0; p < RP_COUNT; p++) {
            float x = B_X0 + (float)p * COL;
            sprite_batch_add(&r->batch, &vv->pose[p], (Vector3){ x, 0, z }, SPRITE_ALTO_DUENDE, 0, col, 1.0f);
            if (vv->pose[p].placeholder) rot(&R, (Vector3){ x, -0.01f, z + 0.5f }, rojo, 1, vv->pose[p].placeholder == 2 ? "resp.(pose 1)" : "placeholder");
        }
    }

    /* ---- ZONA 3: duendes de gradas ---- */
    rot(&R, (Vector3){ C_X0 + 3.2f, 0.1f, 2.0f }, tx, 0, "3 - DUENDES DE GRADAS");
    for (p = 0; p < GP_COUNT; p++) rot(&R, (Vector3){ C_X0 + (float)p * COL, 0.0f, 1.0f }, tx, 0, "%s", POSE_G[p]);
    {
        const GnomeSet *set = &r->set_gradas;
        int filas = set->n_var < 6 ? set->n_var : 6;
        for (v = 0; v < filas; v++) {
            float z = -(float)v * FILA;
            Color col = PAL_TORSOS[v % PAL_TORSOS_COUNT];
            rot(&R, (Vector3){ C_X0 - 1.8f, 0.4f, z }, tx, 0, "variante_%d", v + 1);
            for (p = 0; p < GP_COUNT; p++) {
                float x = C_X0 + (float)p * COL;
                sprite_batch_add(&r->batch, &set->var[v].pose[p], (Vector3){ x, 0, z }, SPRITE_ALTO_GRADAS, 0, col, 1.0f);
                if (set->var[v].pose[p].placeholder)
                    rot(&R, (Vector3){ x, -0.01f, z + 0.5f }, rojo, 1, set->var[v].pose[p].placeholder == 2 ? "resp.(pose 1)" : "placeholder");
            }
        }
        {   /* tira de colores de torso */
            float z = -(float)filas * FILA;
            rot(&R, (Vector3){ C_X0 - 1.8f, 0.4f, z }, tx, 0, "colores de torso");
            for (i = 0; i < PAL_TORSOS_COUNT; i++)
                sprite_batch_add(&r->batch, &set->var[0].pose[GP_MIRANDO], (Vector3){ C_X0 + (float)i * 1.0f, 0, z },
                                 SPRITE_ALTO_GRADAS, 0, PAL_TORSOS[i], 1.0f);
        }
    }

    /* ---- ZONA 4: sprites junto a las reglas de altura, para comparar tamanos ---- */
    {
        const SnailActor *a = &r->snail[0];
        const GnomeVariant *vg = &r->set_gradas.var[0], *vc = &r->set_carrera.var[0];
        snail_actor_queue_fixed(a, &r->batch, (Vector3){ 13.1f + 2.2f, 0, 6.2f }, ORIENT_DERECHA, 0, ESTADO_NORMAL, cuadro);
        sprite_batch_add(&r->batch, &vg->pose[GP_MIRANDO], (Vector3){ 13.1f, 0, 6.2f }, SPRITE_ALTO_GRADAS, 0, PAL_TORSOS[0], 1.0f);
        sprite_batch_add(&r->batch, &vc->pose[RP_CALCULANDO], (Vector3){ 13.1f + 4.4f, 0, 6.2f }, SPRITE_ALTO_DUENDE, 0,
                         (Color){ snail_info(0)->rgb[0], snail_info(0)->rgb[1], snail_info(0)->rgb[2], 255 }, 1.0f);
    }

    /* ================= dibujo ================= */
    BeginDrawing();
    ClearBackground(FONDOS[g->fondo]);
    BeginMode3D(cam);
        dibujar_suelo(g);
        dibujar_escala(&R);
        BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
        rlDrawRenderBatchActive();
        sprite_batch_flush(&r->batch, cam);
        rlDrawRenderBatchActive();
        EndBlendMode();
    EndMode3D();

    for (i = 0; i < R.n; i++) {
        const Rotulo *o = &R.r[i];
        float dx = o->pos.x - cam.position.x, dy = o->pos.y - cam.position.y, dz = o->pos.z - cam.position.z;
        Vector2 sp;
        int w;
        if (o->cerca && dx * dx + dy * dy + dz * dz > 14.0f * 14.0f) continue;
        if (dx * (cam.target.x - cam.position.x) + dy * (cam.target.y - cam.position.y) + dz * (cam.target.z - cam.position.z) <= 0.0f) continue;
        sp = GetWorldToScreen(o->pos, cam);
        w = MeasureText(o->txt, 14);
        DrawText(o->txt, (int)sp.x - w / 2 + 1, (int)sp.y + 1, 14, (Color){ 0, 0, 0, 120 });
        DrawText(o->txt, (int)sp.x - w / 2, (int)sp.y, 14, o->color);
    }
    DrawText(TextFormat("SALA DE PRUEBAS | fondo: %s | cuadro %d%s | %d FPS", FONDO_NOMBRE[g->fondo], cuadro, g->pausa ? " (pausa)" : "", GetFPS()),
             10, 10, 18, tx);
    DrawText("WASD mover | Q/E bajar/subir | clic der. mirar | rueda acercar | SHIFT rapido | 1-4 zona | F fondo | ESPACIO pausa | [ ] cuadro | G salir",
             10, GetScreenHeight() - 26, 16, tx);
    if (g->captura && ++g->frames == 60) {
        Image im;
        rlDrawRenderBatchActive();
        im = LoadImageFromScreen();
        ExportImage(im, g->captura);
        UnloadImage(im);
        g->terminado = 1;
    }
    EndDrawing();
}
