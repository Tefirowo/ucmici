#include "rendering/environment.h"
#include "rendering/palette.h"
#include "core/random.h"

#include <math.h>
#include <string.h>
#include "rlgl.h"

static float frand(Rng *r, float lo, float hi) { return lo + (hi - lo) * (float)rng_unit(r); }
static Vector3 V(float x, float y, float z) { Vector3 v = { x, y, z }; return v; }

static Color pick_flower(Rng *r)
{
    switch ((int)(rng_unit(r) * 4.0) & 3) {
    case 0:  return PAL_FLOWER_A;
    case 1:  return PAL_FLOWER_B;
    case 2:  return PAL_FLOWER_C;
    default: return PAL_FLOWER_D;
    }
}

static Color pick_wood(Rng *r)
{
    float t = (float)rng_unit(r);
    Color base = t < 0.4f ? PAL_WOOD_A : (t < 0.75f ? PAL_WOOD_B : PAL_WOOD_C);
    return pal_shade(base, 0.92f + 0.16f * (float)rng_unit(r));
}

static void add_plank(Environment *e, Vector3 pos, Vector3 size, float yaw, float roll, Color c)
{
    if (e->n_planks >= ENV_MAX_PLANKS) return;
    e->planks[e->n_planks].pos = pos;
    e->planks[e->n_planks].size = size;
    e->planks[e->n_planks].yaw = yaw;
    e->planks[e->n_planks].roll = roll;
    e->planks[e->n_planks].color = c;
    e->n_planks++;
}

static void add_post(Environment *e, Vector3 base, float alto, float radio, Color c)
{
    if (e->n_posts >= ENV_MAX_POSTS) return;
    e->posts[e->n_posts].base = base;
    e->posts[e->n_posts].alto = alto;
    e->posts[e->n_posts].radio = radio;
    e->posts[e->n_posts].color = c;
    e->n_posts++;
}

/* ------------------------------------------------------------------ */

static void build_stands(Environment *e, const Leaf *leaf, Rng *r)
{
    const int TIERS = 4;
    const float tier_dz = 1.05f, tier_dy = 0.75f, seat_step = 0.55f;
    float x0 = leaf->x_start - 0.8f, x1 = leaf->x_finish + 0.8f;
    int k;
    float x;

    e->stand_z0 = -(leaf->wmax + 0.7f);
    for (k = 0; k < TIERS; k++) {
        float z = e->stand_z0 - (float)k * tier_dz;
        float y = -0.35f + (float)k * tier_dy;
        /* Tablones del asiento y contrahuella, con leve desorden */
        for (x = x0; x < x1; x += 1.1f) {
            float len = (x + 1.1f > x1) ? (x1 - x) : 1.08f;
            Color seat = pick_wood(r), riser = pick_wood(r);
            add_plank(e, V(x + len * 0.5f, y + tier_dy * 0.5f, z), V(len, 0.12f, 0.85f),
                      frand(r, -1.2f, 1.2f), frand(r, -0.8f, 0.8f), seat);
            add_plank(e, V(x + len * 0.5f, y + tier_dy * 0.25f, z + 0.43f), V(len, tier_dy * 0.5f, 0.10f),
                      frand(r, -1.0f, 1.0f), 0.0f, riser);
        }
        /* Postes de soporte hasta el vacio */
        for (x = x0 + 0.3f; x < x1; x += 2.3f)
            add_post(e, V(x, -6.0f, z), y + tier_dy * 0.5f + 6.0f, 0.10f, PAL_WOOD_C);
        /* Asientos para espectadores (Etapa 4) */
        for (x = x0 + 0.3f; x < x1 - 0.2f && e->n_slots < ENV_MAX_SLOTS; x += seat_step) {
            EnvSeatSlot *s = &e->slots[e->n_slots++];
            s->pos = V(x + frand(r, -0.06f, 0.06f), y + tier_dy * 0.5f + 0.06f, z);
            s->fila = k;
            s->variante = (int)(rng_unit(r) * 1000.0);
        }
    }
    /* Parches de musgo sobre las gradas */
    for (k = 0; k < 14; k++) {
        float mx = frand(r, x0, x1), mz = e->stand_z0 - frand(r, 0.0f, 3.0f);
        int tier = (int)((e->stand_z0 - mz) / tier_dz);
        add_plank(e, V(mx, -0.35f + (float)tier * tier_dy + tier_dy * 0.5f + 0.07f, mz),
                  V(frand(r, 0.3f, 0.7f), 0.03f, frand(r, 0.25f, 0.5f)), frand(r, 0, 90),
                  0.0f, pal_shade(PAL_MOSS, frand(r, 0.85f, 1.1f)));
    }
}

static void build_far(Environment *e, const Leaf *leaf, Rng *r)
{
    int i;
    float span = leaf->half_len + 20.0f;
    for (i = 0; i < ENV_MAX_TRUNKS; i++) {
        EnvBlob *t = &e->trunks[e->n_trunks++];
        t->pos = V(-span + 2.0f * span * (float)i / (ENV_MAX_TRUNKS - 1) + frand(r, -2.0f, 2.0f),
                   -14.0f, frand(r, -30.0f, -20.0f));
        t->radio = frand(r, 1.1f, 2.5f);
        t->alto = 60.0f;
        t->color = pal_shade(PAL_BARK, frand(r, 0.85f, 1.15f));
    }
    for (i = 0; i < ENV_MAX_CANOPY; i++) {
        EnvBlob *c = &e->canopy[e->n_canopy++];
        c->pos = V(frand(r, -span, span), frand(r, 8.0f, 17.0f), frand(r, -28.0f, -14.0f));
        c->radio = frand(r, 3.0f, 6.5f);
        c->color = pal_lerp(PAL_BUSH_A, PAL_BUSH_B, (float)rng_unit(r));
    }
    for (i = 0; i < ENV_MAX_BUSHES; i++) {
        EnvBlob *b = &e->bushes[e->n_bushes++];
        b->pos = V(frand(r, -span * 0.9f, span * 0.9f), frand(r, -0.8f, 0.4f), frand(r, -16.0f, -11.0f));
        b->radio = frand(r, 0.9f, 1.9f);
        b->color = pal_lerp(PAL_BUSH_A, PAL_BUSH_B, (float)rng_unit(r));
    }
}

/* Punto aleatorio en el margen de la hoja (fuera de los carriles). */
static int margin_point(Rng *r, const Leaf *leaf, float *x, float *z)
{
    int k;
    for (k = 0; k < 60; k++) {
        float xx = frand(r, leaf->x_start - 2.6f, leaf->x_finish + 2.6f);
        float hw = leaf_half_width(leaf, xx);
        float zmin = 3.55f;
        if (xx < leaf->x_start - 0.4f || xx > leaf->x_finish + 0.4f) zmin = 0.6f;  /* puntas libres */
        if (hw - 0.4f > zmin) {
            float s = (rng_unit(r) < 0.5) ? -1.0f : 1.0f;
            *x = xx; *z = s * frand(r, zmin, hw - 0.4f);
            return 1;
        }
    }
    return 0;
}

static void build_plants(Environment *e, const Leaf *leaf, Rng *r)
{
    int i, c;
    float cx[26], cz[26];
    int ncl = 0;

    /* Flores y hongos que crecen en el margen de la hoja */
    for (i = 0; i < 16; i++) {
        float x, z;
        if (!margin_point(r, leaf, &x, &z)) continue;
        EnvPlant *f = &e->flowers[e->n_flowers++];
        f->pos = V(x, leaf_height(leaf, x, z), z);
        f->alto = frand(r, 0.5f, 1.2f);
        f->ancho = frand(r, 0.12f, 0.2f);
        f->fase = frand(r, 0.0f, 6.28f);
        f->color = pick_flower(r);
    }
    /* Flores del fondo, a la altura de los arbustos */
    for (i = 0; i < 10; i++) {
        EnvPlant *f = &e->flowers[e->n_flowers++];
        f->pos = V(frand(r, -leaf->half_len - 6.0f, leaf->half_len + 6.0f), -0.2f, -frand(r, 10.8f, 13.0f));
        f->alto = frand(r, 0.8f, 1.8f);
        f->ancho = frand(r, 0.2f, 0.32f);
        f->fase = frand(r, 0.0f, 6.28f);
        f->color = pick_flower(r);
    }
    for (i = 0; i < 7; i++) {
        float x, z;
        if (!margin_point(r, leaf, &x, &z)) continue;
        EnvPlant *m = &e->mush[e->n_mush++];
        m->pos = V(x, leaf_height(leaf, x, z) - 0.02f, z);
        m->alto = frand(r, 0.2f, 0.42f);
        m->ancho = frand(r, 0.2f, 0.36f);
        m->fase = frand(r, 0.0f, 6.28f);
        m->color = (rng_unit(r) < 0.7) ? PAL_MUSH_CAP : PAL_FLOWER_A;
    }
    /* Pasto: matas en el margen */
    for (c = 0; c < 26; c++)
        if (margin_point(r, leaf, &cx[ncl], &cz[ncl])) ncl++;
    for (i = 0; i < ENV_MAX_GRASS && ncl > 0; i++) {
        EnvPlant *g = &e->grass[e->n_grass++];
        int k = i % ncl;
        float x = cx[k] + frand(r, -0.35f, 0.35f), z = cz[k] + frand(r, -0.25f, 0.25f);
        float hw = leaf_half_width(leaf, x);
        if (z > hw - 0.2f) z = hw - 0.2f;
        if (z < -hw + 0.2f) z = -hw + 0.2f;
        g->pos = V(x, leaf_height(leaf, x, z), z);
        g->alto = frand(r, 0.3f, 0.8f);
        g->ancho = frand(r, 0.05f, 0.09f);
        g->fase = frand(r, 0.0f, 6.28f);
        g->color = pal_lerp(PAL_GRASS_A, PAL_GRASS_B, (float)rng_unit(r));
    }
    /* Helechos oscuros que entran por las esquinas inferiores (primer plano) */
    for (i = 0; i < ENV_MAX_FERNS; i++) {
        EnvPlant *f = &e->ferns[e->n_ferns++];
        float sx = (i % 2 == 0) ? -1.0f : 1.0f;
        f->pos = V(sx * frand(r, leaf->half_len * 0.55f, leaf->half_len + 3.0f), -3.2f, leaf->wmax + frand(r, 0.8f, 2.2f));
        f->alto = frand(r, 3.0f, 4.4f);
        f->ancho = frand(r, 1.6f, 2.4f);
        f->fase = frand(r, 0.0f, 6.28f);
        f->color = pal_shade(PAL_FERN, frand(r, 0.85f, 1.15f));
    }
}

static void build_dew_and_particles(Environment *e, const Leaf *leaf, Rng *r)
{
    int i, tries = 0;
    while (e->n_dew < ENV_MAX_DEW && tries++ < 2000) {
        float x = frand(r, leaf->x_start - 1.5f, leaf->x_finish + 1.5f);
        float hw = leaf_half_width(leaf, x);
        float z = frand(r, -hw + 0.4f, hw - 0.4f);
        if (fabsf(z) < 3.35f && x > leaf->x_start - 0.3f && x < leaf->x_finish + 0.3f) continue; /* carriles libres */
        e->dew[e->n_dew].radio = frand(r, 0.06f, 0.14f);
        e->dew[e->n_dew].pos = V(x, leaf_height(leaf, x, z) + e->dew[e->n_dew].radio * 0.6f, z);
        e->dew[e->n_dew].fase = frand(r, 0.0f, 6.28f);
        e->n_dew++;
    }
    for (i = 0; i < ENV_MAX_PARTICLES; i++) {
        EnvParticle *p = &e->part[e->n_part++];
        p->tipo = (i < 100) ? 0 : (i < 108 ? 1 : 2);
        p->pos = V(frand(r, -leaf->half_len - 4.0f, leaf->half_len + 4.0f),
                   frand(r, 0.3f, 6.0f), frand(r, -7.0f, 7.0f));
        p->fase = frand(r, 0.0f, 6.28f);
        p->vel = frand(r, 0.6f, 1.2f);
        p->rot = frand(r, 0.0f, 360.0f);
    }
}

void env_init(Environment *e, const Leaf *leaf)
{
    Rng r;
    memset(e, 0, sizeof *e);
    rng_seed(&r, 0xB05C0E1ULL);        /* semilla FIJA de decoracion */
    build_far(e, leaf, &r);
    build_stands(e, leaf, &r);
    build_plants(e, leaf, &r);
    build_dew_and_particles(e, leaf, &r);
}

/* ------------------------------------------------------------------ */

float env_wind(const Environment *e, float x, float z)
{
    float gust = 0.55f + 0.45f * sinf(e->time * 0.23f);          /* ráfaga lenta */
    return gust * sinf(e->time * 0.9f + x * 0.35f) * 0.8f + 0.2f * sinf(e->time * 2.3f + z * 1.1f);
}

void env_update(Environment *e, const Leaf *leaf, float dt)
{
    int i;
    float xr = leaf->half_len + 4.0f;
    e->time += dt;
    for (i = 0; i < e->n_part; i++) {
        EnvParticle *p = &e->part[i];
        float w = env_wind(e, p->pos.x, p->pos.z);
        if (p->tipo == 1) {            /* hojas que caen */
            p->pos.x += (0.35f + w * 0.9f) * dt;
            p->pos.y -= 0.35f * p->vel * dt;
            p->rot += 80.0f * dt;
            if (p->pos.y < -1.5f) { p->pos.y = 7.0f; p->pos.x -= 2.0f * xr * 0.5f; }
        } else {
            float v = (p->tipo == 0) ? 1.0f : 0.5f;
            p->pos.x += (0.25f + w * 0.55f) * p->vel * v * dt;
            p->pos.y += (0.06f + 0.10f * sinf(e->time * 0.8f + p->fase)) * dt;
            p->pos.z += 0.08f * sinf(e->time * 0.5f + p->fase) * dt;
            if (p->pos.y > 6.5f) p->pos.y = 0.3f;
        }
        if (p->pos.x > xr) p->pos.x = -xr;
        if (p->pos.x < -xr) p->pos.x = xr;
    }
}

/* ------------------------------------------------------------------ */
/* Dibujo                                                              */
/* ------------------------------------------------------------------ */

static void draw_box(Vector3 p, Vector3 s, float yaw, float roll, Color c)
{
    rlPushMatrix();
    rlTranslatef(p.x, p.y, p.z);
    rlRotatef(yaw, 0, 1, 0);
    rlRotatef(roll, 0, 0, 1);
    DrawCube(V(0, 0, 0), s.x, s.y, s.z, c);
    DrawCubeWires(V(0, 0, 0), s.x, s.y, s.z, pal_shade(c, 0.5f));   /* contorno 1 px */
    rlPopMatrix();
}

static float dist3(Vector3 a, Vector3 b)
{
    float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
    return sqrtf(dx * dx + dy * dy + dz * dz);
}

static void draw_cloth(Vector3 a, Vector3 b, float alto, Color c1, Color c2, float t, float amp, float phase)
{
    /* Banderin colgado entre a y b (z), con ondas de viento */
    const int N = 18;
    int i;
    rlDisableBackfaceCulling();
    rlBegin(RL_QUADS);
    for (i = 0; i < N; i++) {
        float u0 = (float)i / N, u1 = (float)(i + 1) / N;
        Color c = (i % 2 == 0) ? c1 : c2;
        float x0 = a.x + (b.x - a.x) * u0 + amp * sinf(t * 2.6f + u0 * 5.0f + phase);
        float x1 = a.x + (b.x - a.x) * u1 + amp * sinf(t * 2.6f + u1 * 5.0f + phase);
        float z0 = a.z + (b.z - a.z) * u0, z1 = a.z + (b.z - a.z) * u1;
        float y0 = a.y - 0.25f * sinf(u0 * 3.14159f), y1 = a.y - 0.25f * sinf(u1 * 3.14159f);
        rlColor4ub(c.r, c.g, c.b, 255);
        rlVertex3f(x0, y0, z0); rlVertex3f(x1, y1, z1);
        rlVertex3f(x1, y1 - alto, z1); rlVertex3f(x0, y0 - alto, z0);
    }
    rlEnd();
    rlEnableBackfaceCulling();
}

static void draw_mushroom(const EnvPlant *m)
{
    Color cream = PAL_MUSH_STEM;
    DrawCylinder(m->pos, m->ancho * 0.28f, m->ancho * 0.34f, m->alto, 6, cream);
    rlPushMatrix();
    rlTranslatef(m->pos.x, m->pos.y + m->alto, m->pos.z);
    rlScalef(1.0f, 0.55f, 1.0f);
    DrawSphereEx(V(0, 0, 0), m->ancho, 5, 7, m->color);
    rlPopMatrix();
    DrawSphereEx(V(m->pos.x + m->ancho * 0.45f, m->pos.y + m->alto + m->ancho * 0.45f, m->pos.z + m->ancho * 0.3f), m->ancho * 0.14f, 3, 4, cream);
    DrawSphereEx(V(m->pos.x - m->ancho * 0.3f, m->pos.y + m->alto + m->ancho * 0.5f, m->pos.z + m->ancho * 0.1f), m->ancho * 0.11f, 3, 4, cream);
}

static void draw_flower(const Environment *e, const EnvPlant *f)
{
    float w = env_wind(e, f->pos.x, f->pos.z);
    float sway = w * 0.18f + 0.04f * sinf(e->time * 1.7f + f->fase);
    Vector3 top = V(f->pos.x + sway * f->alto, f->pos.y + f->alto, f->pos.z);
    int k;
    DrawCylinderEx(f->pos, top, 0.025f, 0.02f, 4, PAL_GRASS_A);
    for (k = 0; k < 5; k++) {
        float a = f->fase + (float)k * 1.2566f;
        DrawSphereEx(V(top.x + cosf(a) * f->ancho * 0.8f, top.y + sinf(a) * f->ancho * 0.8f, top.z),
                     f->ancho * 0.55f, 3, 4, f->color);
    }
    DrawSphereEx(top, f->ancho * 0.45f, 3, 4, pal_shade(PAL_FLOWER_A, 0.85f));
}

static void draw_grass_blade(const Environment *e, const EnvPlant *g)
{
    float w = env_wind(e, g->pos.x, g->pos.z);
    float bend = (w * 0.35f + 0.08f * sinf(e->time * 2.1f + g->fase)) * g->alto;
    Vector3 tip = V(g->pos.x + bend, g->pos.y + g->alto, g->pos.z);
    rlColor4ub(g->color.r, g->color.g, g->color.b, 255);
    rlVertex3f(g->pos.x - g->ancho, g->pos.y, g->pos.z);
    rlVertex3f(g->pos.x + g->ancho, g->pos.y, g->pos.z);
    rlVertex3f(tip.x, tip.y, tip.z);
}

static void draw_fern(const Environment *e, const EnvPlant *f)
{
    const int FRONDS = 6;
    int i, s;
    float w = env_wind(e, f->pos.x, f->pos.z);
    rlBegin(RL_TRIANGLES);
    rlColor4ub(f->color.r, f->color.g, f->color.b, 255);
    for (i = 0; i < FRONDS; i++) {
        float a = f->fase + (float)i * (6.2832f / FRONDS) * 0.5f - 1.2f;   /* abanico */
        float dirx = cosf(a), dirz = 0.35f * sinf(a * 2.0f);
        float len = f->ancho * (0.7f + 0.3f * sinf((float)i * 2.3f + f->fase));
        Vector3 p = f->pos;
        for (s = 0; s < 7; s++) {
            float t0 = (float)s / 7.0f, t1 = (float)(s + 1) / 7.0f;
            float h0 = f->alto * (t0 - 0.9f * t0 * t0), h1 = f->alto * (t1 - 0.9f * t1 * t1);
            float sw0 = w * 0.25f * t0 * t0, sw1 = w * 0.25f * t1 * t1;
            float wd0 = 0.16f * (1.0f - t0), wd1 = 0.16f * (1.0f - t1);
            Vector3 a0 = V(p.x + dirx * len * t0 + sw0, p.y + h0, p.z + dirz * len * t0);
            Vector3 a1 = V(p.x + dirx * len * t1 + sw1, p.y + h1, p.z + dirz * len * t1);
            rlVertex3f(a0.x, a0.y - wd0, a0.z); rlVertex3f(a1.x, a1.y - wd1, a1.z); rlVertex3f(a0.x, a0.y + wd0, a0.z);
            rlVertex3f(a0.x, a0.y + wd0, a0.z); rlVertex3f(a1.x, a1.y - wd1, a1.z); rlVertex3f(a1.x, a1.y + wd1, a1.z);
        }
    }
    rlEnd();
}

void env_draw_world(const Environment *e, const Leaf *leaf, Vector3 cam)
{
    int i;
    float zr = 2.5f * leaf->lane_w + 0.1f;

    /* --- Fondo lejano: troncos y follaje con niebla por distancia --- */
    for (i = 0; i < e->n_trunks; i++) {
        const EnvBlob *t = &e->trunks[i];
        DrawCylinder(t->pos, t->radio * 0.9f, t->radio, t->alto, 7,
                     pal_fog(t->color, dist3(cam, t->pos), 12.0f, 40.0f));
    }
    for (i = 0; i < e->n_canopy; i++) {
        const EnvBlob *c = &e->canopy[i];
        DrawSphereEx(c->pos, c->radio, 5, 7, pal_fog(c->color, dist3(cam, c->pos), 10.0f, 38.0f));
    }
    for (i = 0; i < e->n_bushes; i++) {
        const EnvBlob *b = &e->bushes[i];
        Color col = pal_fog(b->color, dist3(cam, b->pos), 10.0f, 36.0f);
        DrawSphereEx(b->pos, b->radio, 4, 6, col);
        DrawSphereEx(V(b->pos.x + b->radio * 0.8f, b->pos.y - 0.2f, b->pos.z + 0.3f), b->radio * 0.7f, 4, 6, pal_shade(col, 0.9f));
    }

    /* --- Peciolo: el tallo que sostiene la hoja, cae hacia la niebla --- */
    DrawCylinderEx(V(-leaf->half_len + 0.3f, 0.0f, 0.0f), V(-leaf->half_len - 2.4f, -1.6f, -0.8f),
                   0.15f, 0.2f, 5, pal_shade(PAL_LEAF_EDGE, 0.7f));
    DrawCylinderEx(V(-leaf->half_len - 2.4f, -1.6f, -0.8f), V(-leaf->half_len - 7.0f, -9.0f, -2.0f),
                   0.25f, 0.4f, 6, pal_fog(PAL_BARK, 10.0f, 4.0f, 30.0f));

    /* --- Gradas --- */
    for (i = 0; i < e->n_posts; i++) {
        const EnvPost *p = &e->posts[i];
        DrawCylinder(p->base, p->radio, p->radio * 1.1f, p->alto, 5,
                     pal_fog(p->color, dist3(cam, p->base) , 14.0f, 45.0f));
    }
    for (i = 0; i < e->n_planks; i++) {
        const EnvPlank *p = &e->planks[i];
        draw_box(p->pos, p->size, p->yaw, p->roll, p->color);
    }

    /* --- Postes de salida y meta con banderines --- */
    {
        float xs[2] = { leaf->x_start, leaf->x_finish };
        int k;
        for (k = 0; k < 2; k++) {
            float x = xs[k];
            Color c1 = (k == 0) ? PAL_MOSS : PAL_FLOWER_B;
            Color c2 = (k == 0) ? PAL_CHALK : PAL_FLOWER_A;
            Vector3 pa = V(x, leaf_height(leaf, x, -zr) + 0.0f, -zr);
            Vector3 pb = V(x, leaf_height(leaf, x,  zr) + 0.0f,  zr);
            DrawCylinderEx(pa, V(pa.x, pa.y + 2.4f, pa.z), 0.07f, 0.06f, 5, PAL_WOOD_C);
            DrawCylinderEx(pb, V(pb.x, pb.y + 2.4f, pb.z), 0.07f, 0.06f, 5, PAL_WOOD_C);
            draw_cloth(V(x, pa.y + 2.3f, -zr), V(x, pb.y + 2.3f, zr), 0.45f, c1, c2, e->time, 0.05f, (float)k * 1.7f);
        }
    }

    /* --- Primer plano: pasto, helechos, flores, hongos (sin culling) --- */
    rlDisableBackfaceCulling();
    rlBegin(RL_TRIANGLES);
    for (i = 0; i < e->n_grass; i++) draw_grass_blade(e, &e->grass[i]);
    rlEnd();
    for (i = 0; i < e->n_ferns; i++) draw_fern(e, &e->ferns[i]);
    rlEnableBackfaceCulling();
    for (i = 0; i < e->n_flowers; i++) draw_flower(e, &e->flowers[i]);
    for (i = 0; i < e->n_mush; i++) draw_mushroom(&e->mush[i]);
}

void env_draw_overlay(const Environment *e, const Leaf *leaf, Vector3 cam)
{
    int i;
    (void)cam;

    /* Rocio: gotas semitransparentes con brillo que titila */
    for (i = 0; i < e->n_dew; i++) {
        const EnvDew *d = &e->dew[i];
        float tw = 0.5f + 0.5f * sinf(e->time * 2.0f + d->fase * 3.0f);
        DrawSphereEx(d->pos, d->radio, 4, 6, (Color){ 225, 248, 240, 185 });
        DrawCube(V(d->pos.x - d->radio * 0.35f, d->pos.y + d->radio * 0.45f, d->pos.z + d->radio * 0.3f),
                 d->radio * 0.35f, d->radio * 0.35f, d->radio * 0.35f,
                 (Color){ 255, 255, 255, (unsigned char)(120 + 120 * tw) });
    }

    /* Particulas con viento (aditivas) */
    BeginBlendMode(BLEND_ADDITIVE);
    for (i = 0; i < e->n_part; i++) {
        const EnvParticle *p = &e->part[i];
        if (p->tipo == 0) {
            float a = 0.5f + 0.5f * sinf(e->time * 1.6f + p->fase);
            DrawCube(p->pos, 0.07f, 0.07f, 0.07f, (Color){ 255, 238, 176, (unsigned char)(70 + 110 * a) });
        } else if (p->tipo == 2) {
            DrawCube(p->pos, 0.04f, 0.04f, 0.04f, (Color){ 255, 255, 235, 90 });
        }
    }
    EndBlendMode();
    /* Hojitas que caen (opacas, giran) */
    for (i = 0; i < e->n_part; i++) {
        const EnvParticle *p = &e->part[i];
        if (p->tipo != 1) continue;
        rlPushMatrix();
        rlTranslatef(p->pos.x, p->pos.y, p->pos.z);
        rlRotatef(p->rot, 0.3f, 0.8f, 0.2f);
        DrawCube(V(0, 0, 0), 0.30f, 0.02f, 0.16f, PAL_LEAF_EDGE);
        rlPopMatrix();
    }

    leaf_draw_finish_glow(leaf, e->time);
}
