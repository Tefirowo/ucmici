#include "rendering/leaf.h"
#include "rendering/palette.h"
#include "core/random.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "rlgl.h"
#include "raymath.h"

/* ------------------------------------------------------------------ */
/* Utilidades                                                          */
/* ------------------------------------------------------------------ */

static float smoothstepf(float a, float b, float x)
{
    float t = pal_clampf((x - a) / (b - a), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

static Vector3 v3(float x, float y, float z) { Vector3 v = { x, y, z }; return v; }
static Vector3 v3sub(Vector3 a, Vector3 b) { return v3(a.x - b.x, a.y - b.y, a.z - b.z); }
static Vector3 v3cross(Vector3 a, Vector3 b)
{
    return v3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}
static float v3dot(Vector3 a, Vector3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static float v3len(Vector3 a) { return sqrtf(v3dot(a, a)); }

/* Luz: arriba, a la izquierda y un poco hacia la camara (mañana). */
static float light_factor(Vector3 n)
{
    static const float L[3] = { -0.45f, 0.80f, 0.40f };
    float len = sqrtf(L[0] * L[0] + L[1] * L[1] + L[2] * L[2]);
    float d = (n.x * L[0] + n.y * L[1] + n.z * L[2]) / len;
    if (d < 0.0f) d = 0.0f;
    return 0.58f + 0.52f * d;      /* ambiente + difusa */
}

/* ------------------------------------------------------------------ */
/* Constructor de mallas (triangulos sin indices, color por vertice)   */
/* ------------------------------------------------------------------ */

typedef struct {
    float         *v;
    unsigned char *c;
    int            n;      /* vertices */
    int            cap;
} MeshBuilder;

static void mb_init(MeshBuilder *b)
{
    b->cap = 3 * 4096;
    b->n = 0;
    b->v = (float *)malloc((size_t)b->cap * 3 * sizeof(float));
    b->c = (unsigned char *)malloc((size_t)b->cap * 4);
}

/* Agrega un triangulo orientado para que su cara frontal mire hacia `ref`
 * (asi no hay que razonar sobre el sentido de giro de cada llamada). */
static void mb_tri(MeshBuilder *b, Vector3 p0, Vector3 p1, Vector3 p2, Color col, Vector3 ref)
{
    Vector3 n = v3cross(v3sub(p1, p0), v3sub(p2, p0));
    float area = v3len(n);
    int k;
    Vector3 pts[3];

    if (area < 1e-7f) return;                       /* triangulo degenerado */
    if (v3dot(n, ref) < 0.0f) { Vector3 t = p1; p1 = p2; p2 = t; }

    if (b->n + 3 > b->cap) {
        b->cap *= 2;
        b->v = (float *)realloc(b->v, (size_t)b->cap * 3 * sizeof(float));
        b->c = (unsigned char *)realloc(b->c, (size_t)b->cap * 4);
    }
    pts[0] = p0; pts[1] = p1; pts[2] = p2;
    for (k = 0; k < 3; k++) {
        b->v[(b->n + k) * 3 + 0] = pts[k].x;
        b->v[(b->n + k) * 3 + 1] = pts[k].y;
        b->v[(b->n + k) * 3 + 2] = pts[k].z;
        b->c[(b->n + k) * 4 + 0] = col.r;
        b->c[(b->n + k) * 4 + 1] = col.g;
        b->c[(b->n + k) * 4 + 2] = col.b;
        b->c[(b->n + k) * 4 + 3] = 255;
    }
    b->n += 3;
}

static Vector3 tri_normal_up(Vector3 a, Vector3 b, Vector3 c)
{
    Vector3 n = v3cross(v3sub(b, a), v3sub(c, a));
    float l = v3len(n);
    if (l < 1e-9f) return v3(0, 1, 0);
    n = v3(n.x / l, n.y / l, n.z / l);
    if (n.y < 0.0f) n = v3(-n.x, -n.y, -n.z);
    return n;
}

static Mesh mb_to_mesh(MeshBuilder *b)
{
    Mesh m;
    memset(&m, 0, sizeof m);
    m.vertexCount = b->n;
    m.triangleCount = b->n / 3;
    m.vertices = b->v;
    m.colors = b->c;
    UploadMesh(&m, false);
    return m;
}

/* ------------------------------------------------------------------ */
/* Forma, altura y mapeo                                               */
/* ------------------------------------------------------------------ */

static float shape_ratio(float x, float half_len)
{
    float u = fabsf(x / half_len);
    float env, lobe;
    if (u >= 1.0f) return 0.0f;
    env = powf(1.0f - u * u * u, 0.6f);
    lobe = 0.88f + 0.12f * (0.5f + 0.5f * sinf(x * 1.85f + 0.7f) * cosf(x * 0.6f));
    return env * lobe;
}

float leaf_half_width(const Leaf *l, float x)
{
    return l->wmax * shape_ratio(x, l->half_len);
}

float leaf_height(const Leaf *l, float x, float z)
{
    float hw = leaf_half_width(l, x);
    float y = 0.0f, q, d;
    int i;

    if (hw > 0.05f) {
        float t = z / hw;
        y += 0.20f * t * t;                          /* bordes algo curvados */
    }
    y -= 0.06f * expf(-(z * z) / (0.35f * 0.35f));   /* nervadura central */

    q = x * 0.55f - fabsf(z) * 0.45f;                /* nervaduras laterales */
    d = fabsf(sinf(q * 3.14159265f));
    if (d < 0.12f) y -= (0.12f - d) * 0.30f;

    y += 0.03f * sinf(x * 1.7f + z * 1.1f) * sinf(z * 2.3f - x * 0.9f);

    for (i = 0; i < l->n_bumps; i++) {               /* hoyuelos y bultos */
        float dx = x - l->bumps[i].x, dz = z - l->bumps[i].z;
        float r = l->bumps[i].radio;
        y += l->bumps[i].altura * expf(-(dx * dx + dz * dz) / (r * r));
    }
    return y;
}

float leaf_x_for_cm(const Leaf *l, float cm)
{
    return l->x_start + cm * LEAF_CM_TO_WORLD;
}

float leaf_lane_z(const Leaf *l, int lane)
{
    return ((float)lane - 2.0f) * l->lane_w;
}

/* Color de una cara de la hoja segun posicion, pendiente y sombras. */
static Color body_color(const Leaf *l, Vector3 c, Vector3 n)
{
    float hw = leaf_half_width(l, c.x);
    float edge = hw > 0.05f ? 1.0f - fabsf(c.z) / hw : 0.0f;
    float noise = 0.5f + 0.5f * sinf(c.x * 2.1f + 0.7f) * sinf(c.z * 1.7f - 1.3f);
    float q = c.x * 0.55f - fabsf(c.z) * 0.45f;
    float d = fabsf(sinf(q * 3.14159265f));
    Color col = pal_lerp(PAL_LEAF_DARK, PAL_LEAF_LIGHT, 0.25f + noise * 0.55f);
    float shade;

    if (d < 0.16f) col = pal_lerp(col, PAL_LEAF_VEIN, (0.16f - d) / 0.16f * 1.0f);
    if (fabsf(c.z) < 0.34f) col = pal_lerp(col, PAL_LEAF_VEIN, 0.85f);
    if (edge < 0.14f) col = pal_lerp(col, PAL_LEAF_EDGE, (0.14f - edge) / 0.14f);

    shade = light_factor(n);
    /* Sombra de las gradas sobre el borde lejano de la hoja */
    shade *= 0.78f + 0.22f * smoothstepf(-hw, -hw + 2.4f, c.z);
    return pal_shade(col, shade);
}

/* ------------------------------------------------------------------ */
/* Pintura: franjas, lineas, salida y meta                             */
/* ------------------------------------------------------------------ */

/* Quad pintado sobre la hoja. z0a/z1a son los bordes en x0, z0b/z1b en x1.
 * Se subdivide en Z para seguir las ondulaciones de la hoja. */
static void paint_quad(MeshBuilder *b, const Leaf *l, float x0, float x1,
                       float z0a, float z1a, float z0b, float z1b,
                       float off, Color col)
{
    const int SUB = 3;
    int k;
    for (k = 0; k < SUB; k++) {
        float ta = (float)k / SUB, tb = (float)(k + 1) / SUB;
        float za0 = z0a + (z1a - z0a) * ta, za1 = z0a + (z1a - z0a) * tb;
        float zb0 = z0b + (z1b - z0b) * ta, zb1 = z0b + (z1b - z0b) * tb;
        Vector3 p00 = v3(x0, leaf_height(l, x0, za0) + off, za0);
        Vector3 p01 = v3(x0, leaf_height(l, x0, za1) + off, za1);
        Vector3 p10 = v3(x1, leaf_height(l, x1, zb0) + off, zb0);
        Vector3 p11 = v3(x1, leaf_height(l, x1, zb1) + off, zb1);
        Vector3 n1 = tri_normal_up(p00, p10, p11), n2 = tri_normal_up(p00, p11, p01);
        Vector3 up = v3(0, 1, 0);
        mb_tri(b, p00, p10, p11, pal_shade(col, light_factor(n1)), up);
        mb_tri(b, p00, p11, p01, pal_shade(col, light_factor(n2)), up);
    }
}

/* Borde de carril con un temblor "hecho a mano". */
static float wobble(float x, float seed)
{
    return 0.028f * sinf(x * 2.3f + seed) + 0.018f * sinf(x * 5.1f + seed * 2.0f);
}

static void build_paint(MeshBuilder *b, const Leaf *l)
{
    const float step = 0.2f;
    const float half_total = 2.5f * l->lane_w;
    Rng rng;
    int lane, j, k, cols;
    float x;

    /* Franjas de los 5 carriles (tonos alternados) */
    for (lane = 0; lane < NUM_CARACOLES; lane++) {
        Color tint = (lane % 2 == 0) ? PAL_LANE_A : PAL_LANE_B;
        for (x = l->x_start; x < l->x_finish - 1e-4f; x += step) {
            float xe = x + step > l->x_finish ? l->x_finish : x + step;
            float zlo = ((float)lane - 2.5f) * l->lane_w + 0.045f;
            float zhi = ((float)lane - 1.5f) * l->lane_w - 0.045f;
            paint_quad(b, l, x, xe,
                       zlo + wobble(x, (float)lane),  zhi + wobble(x, (float)lane + 1.0f),
                       zlo + wobble(xe, (float)lane), zhi + wobble(xe, (float)lane + 1.0f),
                       0.040f, tint);
        }
    }

    /* Lineas divisorias: continuas en los bordes, a trazos entre carriles */
    rng_seed(&rng, 0xC4A1CULL);
    for (j = 0; j <= NUM_CARACOLES; j++) {
        float zc = ((float)j - 2.5f) * l->lane_w;
        float hw = (j == 0 || j == NUM_CARACOLES) ? 0.05f : 0.032f;
        x = l->x_start;
        while (x < l->x_finish) {
            float dash = (j == 0 || j == NUM_CARACOLES) ? step : 0.50f + 0.10f * (float)rng_unit(&rng);
            float gap  = (j == 0 || j == NUM_CARACOLES) ? 0.0f  : 0.26f + 0.10f * (float)rng_unit(&rng);
            float xe = x + dash > l->x_finish ? l->x_finish : x + dash;
            float s = (float)j;
            paint_quad(b, l, x, xe,
                       zc - hw + wobble(x, s),  zc + hw + wobble(x, s),
                       zc - hw + wobble(xe, s), zc + hw + wobble(xe, s),
                       0.062f, PAL_CHALK);
            x = xe + gap;
        }
    }

    /* Linea de salida: barra de tiza */
    paint_quad(b, l, l->x_start - 0.11f, l->x_start + 0.11f,
               -half_total, half_total, -half_total, half_total, 0.070f, PAL_CHALK);

    /* Linea de meta: tablero de ajedrez de dos filas */
    cols = (int)(2.0f * half_total / 0.5f + 0.5f);
    for (k = 0; k < cols; k++) {
        float za = -half_total + (2.0f * half_total) * (float)k / cols;
        float zb = -half_total + (2.0f * half_total) * (float)(k + 1) / cols;
        paint_quad(b, l, l->x_finish - 0.25f, l->x_finish, za, zb, za, zb, 0.070f,
                   (k % 2 == 0) ? PAL_CHECK_DARK : PAL_CHALK);
        paint_quad(b, l, l->x_finish, l->x_finish + 0.25f, za, zb, za, zb, 0.070f,
                   (k % 2 == 0) ? PAL_CHALK : PAL_CHECK_DARK);
    }
}

/* ------------------------------------------------------------------ */
/* Construccion de la hoja                                             */
/* ------------------------------------------------------------------ */

static void build_body(MeshBuilder *b, const Leaf *l)
{
    int nx = (int)(2.0f * l->half_len * 7.0f) + 8;
    const int nz = 34;
    Vector3 *P = (Vector3 *)malloc((size_t)(nx + 1) * (nz + 1) * sizeof(Vector3));
    Vector3 up = v3(0, 1, 0);
    int i, j;

    for (i = 0; i <= nx; i++) {
        float x = -l->half_len + 2.0f * l->half_len * (float)i / nx;
        float hw = leaf_half_width(l, x);
        for (j = 0; j <= nz; j++) {
            float t = -1.0f + 2.0f * (float)j / nz;
            float z = t * hw;
            P[i * (nz + 1) + j] = v3(x, leaf_height(l, x, z), z);
        }
    }
    for (i = 0; i < nx; i++) {
        for (j = 0; j < nz; j++) {
            Vector3 a = P[i * (nz + 1) + j],       bb = P[(i + 1) * (nz + 1) + j];
            Vector3 c = P[(i + 1) * (nz + 1) + j + 1], d = P[i * (nz + 1) + j + 1];
            Vector3 n1 = tri_normal_up(a, bb, c), n2 = tri_normal_up(a, c, d);
            Vector3 c1 = v3((a.x + bb.x + c.x) / 3, (a.y + bb.y + c.y) / 3, (a.z + bb.z + c.z) / 3);
            Vector3 c2 = v3((a.x + c.x + d.x) / 3, (a.y + c.y + d.y) / 3, (a.z + c.z + d.z) / 3);
            mb_tri(b, a, bb, c, body_color(l, c1, n1), up);
            mb_tri(b, a, c, d, body_color(l, c2, n2), up);
        }
        /* Borde con grosor en ambos lados */
        for (j = 0; j <= nz; j += nz) {
            Vector3 a = P[i * (nz + 1) + j], bb = P[(i + 1) * (nz + 1) + j];
            Vector3 a2 = v3(a.x, a.y - 0.17f, a.z), b2 = v3(bb.x, bb.y - 0.17f, bb.z);
            Vector3 out = v3(0, 0, j == 0 ? -1.0f : 1.0f);
            Color sc = pal_shade(PAL_LEAF_EDGE, 0.62f);
            mb_tri(b, a, bb, b2, sc, out);
            mb_tri(b, a, b2, a2, sc, out);
        }
    }
    free(P);
}

void leaf_init(Leaf *l, float pista_cm)
{
    MeshBuilder mb;
    Rng rng;
    float min_ratio = 1.0f, x;
    int i;

    memset(l, 0, sizeof *l);
    l->pista_cm = pista_cm;
    l->track_len = pista_cm * LEAF_CM_TO_WORLD;
    l->x_start = -l->track_len * 0.5f;
    l->x_finish = l->track_len * 0.5f;
    l->half_len = l->track_len * 0.5f + 3.6f;
    l->lane_w = LEAF_LANE_WIDTH;

    /* La hoja debe ser lo bastante ancha para contener los 5 carriles en
     * toda la pista, aunque sus lobulos se estrechen. */
    for (x = l->x_start - 0.6f; x <= l->x_finish + 0.6f; x += 0.1f) {
        float r = shape_ratio(x, l->half_len);
        if (r < min_ratio) min_ratio = r;
    }
    l->wmax = (3.5f / (min_ratio > 0.2f ? min_ratio : 0.2f));
    if (l->wmax < 5.0f) l->wmax = 5.0f;

    /* Hoyuelos (negativos) y bultos (positivos), siempre los mismos */
    rng_seed(&rng, 0xBA0B0ULL);
    l->n_bumps = LEAF_MAX_BUMPS;
    for (i = 0; i < l->n_bumps; i++) {
        float xx = (float)(rng_unit(&rng) * 2.0 - 1.0) * (l->half_len - 1.0f);
        float hw = leaf_half_width(l, xx);
        l->bumps[i].x = xx;
        l->bumps[i].z = (float)(rng_unit(&rng) * 2.0 - 1.0) * hw * 0.85f;
        l->bumps[i].radio = 0.25f + 0.25f * (float)rng_unit(&rng);
        l->bumps[i].altura = (i % 3 == 0 ? 1.0f : -1.0f) * (0.04f + 0.04f * (float)rng_unit(&rng));
    }

    mb_init(&mb); build_body(&mb, l); l->body = mb_to_mesh(&mb);
    mb_init(&mb); build_paint(&mb, l); l->paint = mb_to_mesh(&mb);
    l->mat = LoadMaterialDefault();
    l->ready = 1;
}

void leaf_unload(Leaf *l)
{
    if (!l->ready) return;
    UnloadMesh(l->body);
    UnloadMesh(l->paint);
    l->ready = 0;
}

void leaf_draw(const Leaf *l)
{
    DrawMesh(l->body, l->mat, MatrixIdentity());
    DrawMesh(l->paint, l->mat, MatrixIdentity());
}

/* Cortina de luz dorada en la meta (aditiva). */
void leaf_draw_finish_glow(const Leaf *l, float time)
{
    float pulse = 0.65f + 0.35f * sinf(time * 2.4f);
    float zr = 2.5f * l->lane_w;
    float x = l->x_finish;
    float y0 = leaf_height(l, x, 0.0f) + 0.08f;
    unsigned char a_bottom = (unsigned char)(150.0f * pulse);

    BeginBlendMode(BLEND_ADDITIVE);
    rlDisableBackfaceCulling();
    rlBegin(RL_QUADS);
        rlColor4ub(PAL_GLOW_GOLD.r, PAL_GLOW_GOLD.g, PAL_GLOW_GOLD.b, a_bottom);
        rlVertex3f(x, y0, -zr);
        rlVertex3f(x, y0,  zr);
        rlColor4ub(PAL_GLOW_GOLD.r, PAL_GLOW_GOLD.g, PAL_GLOW_GOLD.b, 0);
        rlVertex3f(x, y0 + 2.0f + 0.2f * pulse,  zr);
        rlVertex3f(x, y0 + 2.0f + 0.2f * pulse, -zr);
    rlEnd();
    rlEnableBackfaceCulling();
    EndBlendMode();
}
