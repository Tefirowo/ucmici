#include "rendering/renderer.h"
#include "rendering/palette.h"
#include "race/snail.h"
#include "rendering/sprites.h"
#include "rendering/sprite_config.h"
#include "core/random.h"

#include <math.h>
#include <stdlib.h>
#include "rlgl.h"

#define TARGET_INTERNAL_H 270   /* altura interna objetivo; define lo "chunky" del pixel */

/* ------------------------------------------------------------------ */
/* Texturas generadas por codigo (vineta, grano, placeholders)          */
/* ------------------------------------------------------------------ */

static Texture2D make_vignette(void)
{
    const int W = 128, H = 72;
    Image img = GenImageColor(W, H, BLANK);
    int x, y;
    for (y = 0; y < H; y++) {
        for (x = 0; x < W; x++) {
            float dx = ((float)x / (W - 1)) * 2.0f - 1.0f;
            float dy = ((float)y / (H - 1)) * 2.0f - 1.0f;
            float d = sqrtf(dx * dx * 0.8f + dy * dy * 1.1f);
            float a = powf(pal_clampf((d - 0.55f) / 0.75f, 0.0f, 1.0f), 1.7f) * 175.0f;
            ImageDrawPixel(&img, x, y, (Color){ 20, 26, 20, (unsigned char)a });
        }
    }
    {
        Texture2D t = LoadTextureFromImage(img);
        UnloadImage(img);
        SetTextureFilter(t, TEXTURE_FILTER_BILINEAR);
        return t;
    }
}

static Texture2D make_grain(void)
{
    const int S = 128;
    Image img = GenImageColor(S, S, BLANK);
    Rng r;
    int x, y;
    rng_seed(&r, 0x6A41ULL);
    for (y = 0; y < S; y++)
        for (x = 0; x < S; x++) {
            unsigned char v = (rng_unit(&r) < 0.5) ? 0 : 255;
            unsigned char a = (unsigned char)(rng_unit(&r) * 16.0);
            ImageDrawPixel(&img, x, y, (Color){ v, v, v, a });
        }
    {
        Texture2D t = LoadTextureFromImage(img);
        UnloadImage(img);
        SetTextureFilter(t, TEXTURE_FILTER_POINT);
        SetTextureWrap(t, TEXTURE_WRAP_REPEAT);
        return t;
    }
}

/* ------------------------------------------------------------------ */

static void create_target(Renderer *r)
{
    int sc;
    r->win_w = GetScreenWidth();
    r->win_h = GetScreenHeight();
    sc = (int)floorf((float)r->win_h / (float)TARGET_INTERNAL_H + 0.5f);
    if (sc < 2) sc = 2;
    r->pixel_scale = sc;
    r->iw = (r->win_w + sc - 1) / sc;
    r->ih = (r->win_h + sc - 1) / sc;
    r->rt = LoadRenderTexture(r->iw, r->ih);
    SetTextureFilter(r->rt.texture, TEXTURE_FILTER_POINT);
}

static void confetti_update(Renderer *r, float dt)
{
    const float gravity = 220.0f;
    int i = 0;
    while (i < r->confetti_count) {
        ConfettiParticle *p = &r->confetti[i];
        p->life -= dt;
        p->velocity.y += gravity * dt;
        p->pos.x += p->velocity.x * dt;
        p->pos.y += p->velocity.y * dt;
        p->angle += p->spin * dt;
        if (p->life <= 0.0f || p->pos.y > (float)r->win_h + 32.0f ||
            p->pos.x < -32.0f || p->pos.x > (float)r->win_w + 32.0f) {
            r->confetti[i] = r->confetti[--r->confetti_count];
            continue;
        }
        i++;
    }
}

static void draw_confetti(const Renderer *r)
{
    int i;
    for (i = 0; i < r->confetti_count; i++) {
        const ConfettiParticle *p = &r->confetti[i];
        Color color = p->color;
        Rectangle piece = { p->pos.x, p->pos.y, p->width, p->height };
        Vector2 center = { p->width * 0.5f, p->height * 0.5f };
        if (p->life < 0.6f)
            color.a = (unsigned char)(255.0f * p->life / 0.6f);
        DrawRectanglePro(piece, center, p->angle, color);
    }
}

void renderer_confetti_burst(Renderer *r, uint64_t seed)
{
    static const Color colors[] = {
        { 255,  65,  80, 255 }, { 255, 195,  45, 255 },
        {  55, 205, 115, 255 }, {  55, 155, 255, 255 },
        { 205,  85, 235, 255 }, { 255, 105, 175, 255 },
        {  60, 220, 205, 255 }, { 255, 130,  45, 255 }
    };
    Rng rng;
    int i;

    rng_seed(&rng, seed ^ 0xC0F3E771ULL);
    r->confetti_count = RENDERER_CONFETTI_MAX;
    for (i = 0; i < r->confetti_count; i++) {
        ConfettiParticle *p = &r->confetti[i];
        p->pos.x = (float)rng_unit(&rng) * (float)r->win_w;
        p->pos.y = -(float)rng_unit(&rng) * (float)r->win_h * 0.8f;
        p->velocity.x = ((float)rng_unit(&rng) * 2.0f - 1.0f) * 60.0f;
        p->velocity.y = 80.0f + (float)rng_unit(&rng) * 120.0f;
        p->life = 2.5f + (float)rng_unit(&rng) * 1.5f;
        p->angle = (float)rng_unit(&rng) * 360.0f;
        p->spin = ((float)rng_unit(&rng) * 2.0f - 1.0f) * 240.0f;
        p->width = 6.0f + (float)rng_unit(&rng) * 7.0f;
        p->height = 9.0f + (float)rng_unit(&rng) * 9.0f;
        p->color = colors[rng_range(&rng, 0, (int)(sizeof colors / sizeof colors[0]) - 1)];
    }
}

static void init_podium_crowd(Renderer *r)
{
    static const Vector3 positions[] = {
        { -1.85f, 0.02f, -3.80f }, { -1.85f, 0.02f, -3.15f },
        { -1.85f, 0.02f, -2.50f }, { -1.85f, 0.02f,  2.50f },
        { -1.85f, 0.02f,  3.15f }, { -1.85f, 0.02f,  3.80f },
        { -2.45f, 0.02f, -3.65f }, { -2.45f, 0.02f, -2.95f },
        { -2.45f, 0.02f,  2.95f }, { -2.45f, 0.02f,  3.65f },
        { -1.60f, 0.02f, -4.15f }, { -1.00f, 0.02f, -4.15f },
        { -0.40f, 0.02f, -4.15f }, {  0.20f, 0.02f, -4.15f },
        {  0.80f, 0.02f, -4.15f }, {  1.40f, 0.02f, -4.15f },
        {  2.00f, 0.02f, -4.15f }, { -1.60f, 0.02f,  4.15f },
        { -1.00f, 0.02f,  4.15f }, { -0.40f, 0.02f,  4.15f },
        {  0.20f, 0.02f,  4.15f }, {  0.80f, 0.02f,  4.15f },
        {  1.40f, 0.02f,  4.15f }, {  2.00f, 0.02f,  4.15f },
        {  2.55f, 0.02f, -3.65f }, {  2.55f, 0.02f, -3.00f },
        {  2.55f, 0.02f,  3.00f }, {  2.55f, 0.02f,  3.65f }
    };
    int i;
    crowd_init(&r->podium_crowd, &r->env, r->set_gradas.n_var);
    r->podium_crowd.n = (int)(sizeof positions / sizeof positions[0]);
    r->podium_crowd.mood = CROWD_ESPECTANTE;
    r->podium_crowd.mood_prev = CROWD_ESPECTANTE;
    r->podium_crowd.mood_t = 99.0f;
    for (i = 0; i < r->podium_crowd.n; i++) {
        Spectator *s = &r->podium_crowd.s[i];
        s->pos = positions[i];
        s->variante = i % r->set_gradas.n_var;
        s->color_idx = (i * 3) % PAL_TORSOS_COUNT;
        s->fase = (float)i * 0.63f;
        s->vel = 0.45f + 0.08f * (float)(i % 3);
        s->retraso = 0.08f * (float)i;
        s->escala = 0.82f + 0.09f * (float)(i % 4);
        s->estilo = i % 2;
    }
}

void renderer_init(Renderer *r, float pista_cm)
{
    int i;
    r->time = 0.0f;
    r->podium_active = 0;
    r->podium_visible = 0;
    r->podium_time = 0.0f;
    r->confetti_count = 0;
    create_target(r);
    leaf_init(&r->leaf, pista_cm);
    env_init(&r->env, &r->leaf);
    cam_init(&r->cam, &r->leaf, (float)r->iw / (float)r->ih);
    r->vignette = make_vignette();
    r->grain = make_grain();
    sprite_batch_init(&r->batch);
    sprite_batch_set_debug_bounds(&r->batch, 0);
    gnome_set_load_gradas(&r->set_gradas);
    gnome_set_load_carrera(&r->set_carrera);
    for (i = 0; i < NUM_CARACOLES; i++) {
        snail_actor_load(&r->snail[i], i);
        race_gnome_init(&r->racer[i], leaf_x_for_cm(&r->leaf, 0.0f) + DUENDE_DIST_X);
        r->shown_cm[i] = 0.0f;
    }
    crowd_init(&r->crowd, &r->env, r->set_gradas.n_var);
    init_podium_crowd(r);
    r->leader_lane = 2;
}

void renderer_unload(Renderer *r)
{
    int i;
    UnloadRenderTexture(r->rt);
    UnloadTexture(r->vignette);
    UnloadTexture(r->grain);
    for (i = 0; i < NUM_CARACOLES; i++) snail_actor_unload(&r->snail[i]);
    gnome_set_unload(&r->set_gradas);
    gnome_set_unload(&r->set_carrera);
    sprite_batch_free(&r->batch);
    leaf_unload(&r->leaf);
}

void renderer_set_track_length(Renderer *r, float pista_cm)
{
    ShotId keep = r->cam.shot;
    leaf_unload(&r->leaf);
    leaf_init(&r->leaf, pista_cm);
    env_init(&r->env, &r->leaf);
    crowd_init(&r->crowd, &r->env, r->set_gradas.n_var);
    cam_init(&r->cam, &r->leaf, (float)r->iw / (float)r->ih);
    cam_set_shot(&r->cam, keep);
}

void renderer_update(Renderer *r, const Race *race, float dt)
{
    int i;
    float lead_cm = 0.0f, tail_cm = 0.0f, k = 1.0f - expf(-6.0f * dt);

    if (GetScreenWidth() != r->win_w || GetScreenHeight() != r->win_h) {
        UnloadRenderTexture(r->rt);
        create_target(r);
    }
    r->time += dt;
    if (r->podium_active) r->podium_time += dt;
    env_update(&r->env, &r->leaf, dt);

    for (i = 0; i < NUM_CARACOLES; i++) {
        float target = race ? (float)race->distancias[i] : 0.0f;
        float vel = fabsf(target - r->shown_cm[i]) * 6.0f;      /* cm/s visual */
        r->shown_cm[i] += (target - r->shown_cm[i]) * k;
        if (r->shown_cm[i] > lead_cm) lead_cm = r->shown_cm[i];
        if (i == 0 || r->shown_cm[i] < tail_cm) tail_cm = r->shown_cm[i];
        snail_actor_update(&r->snail[i], dt, vel);
        race_gnome_update(&r->racer[i], dt, leaf_x_for_cm(&r->leaf, r->shown_cm[i]) + DUENDE_DIST_X);
    }
    crowd_update(&r->crowd, dt);
    crowd_update(&r->podium_crowd, dt);
    confetti_update(r, dt);
    r->leader_lane = race ? race_leader(race) : 2;
    if (r->cam.shot == SHOT_TRACKING &&
        r->cam.focus_lane >= 0 && r->cam.focus_lane < NUM_CARACOLES) {
        lead_cm = r->shown_cm[r->cam.focus_lane];
        r->leader_lane = r->cam.focus_lane;
    }
    cam_update(&r->cam, &r->leaf, (float)r->iw / (float)r->ih,
               leaf_x_for_cm(&r->leaf, lead_cm),
               leaf_x_for_cm(&r->leaf, tail_cm), r->leader_lane, dt);
}

/* ------------------------------------------------------------------ */

static int podium_rank(const Renderer *r, int id)
{
    int rank;
    for (rank = 0; rank < NUM_CARACOLES; rank++)
        if (r->podium_ids[rank] == id) return rank;
    return NUM_CARACOLES;
}

static float podium_z(int rank)
{
    static const float z[3] = { 0.0f, 1.55f, -1.55f };
    return rank >= 0 && rank < 3 ? z[rank] : 0.0f;
}

static float podium_height(int rank)
{
    static const float heights[3] = { 1.05f, 0.76f, 0.52f };
    return rank >= 0 && rank < 3 ? heights[rank] : 0.0f;
}

static void podium_sprite_feet(const Renderer *r, int id, Vector3 *snail, Vector3 *gnome)
{
    int rank = podium_rank(r, id);
    float z = podium_z(rank);
    float bounce = 0.025f * fabsf(sinf(r->podium_time * 3.0f + (float)rank));
    *snail = (Vector3){ 0.0f, podium_height(rank) + bounce + 0.02f, z };
    *gnome = (Vector3){ 0.92f, 0.02f, z };
}

static void draw_podium_stands(const Renderer *r)
{
    static const Color colors[3] = {
        { 224, 179, 69, 255 }, { 177, 190, 201, 255 }, { 157, 105, 70, 255 }
    };
    int rank;
    if (!r->podium_active) return;
    for (rank = 0; rank < 3; rank++) {
        if (rank < 3 - r->podium_visible) continue;
        float z = podium_z(rank);
        float h = podium_height(rank);
        DrawCube((Vector3){ -0.02f, h * 0.5f, z }, 0.88f, h, 1.08f, colors[rank]);
        DrawCubeWires((Vector3){ -0.02f, h * 0.5f, z }, 0.88f, h, 1.08f,
                      (Color){ 68, 51, 36, 255 });
        DrawCube((Vector3){ 0.43f, h - 0.06f, z }, 0.07f, 0.12f, 1.12f,
                 (Color){ 245, 220, 154, 255 });
    }
}

static void draw_podium_stage(void)
{
    const Color floor = { 27, 24, 35, 255 };
    const Color wall = { 21, 20, 33, 255 };
    DrawCube((Vector3){ -0.3f, -0.32f, 0.0f }, 6.8f, 0.64f, 9.0f, floor);
    DrawCube((Vector3){ -3.1f, 2.8f, 0.0f }, 0.28f, 6.0f, 9.2f, wall);
    DrawCube((Vector3){ -2.85f, 2.8f, -4.25f }, 0.6f, 5.8f, 0.7f,
             (Color){ 100, 26, 42, 255 });
    DrawCube((Vector3){ -2.85f, 2.8f, 4.25f }, 0.6f, 5.8f, 0.7f,
             (Color){ 100, 26, 42, 255 });
    DrawCube((Vector3){ -2.88f, 5.45f, 0.0f }, 0.55f, 0.32f, 8.5f,
             (Color){ 150, 43, 55, 255 });
    DrawCube((Vector3){ 0.1f, 0.025f, 0.0f }, 5.9f, 0.05f, 7.8f,
             (Color){ 71, 48, 47, 255 });
}

static float smooth01(float t)
{
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    return t * t * (3.0f - 2.0f * t);
}

static void draw_podium_lights(const Renderer *r)
{
    static const Color colors[3] = {
        { 255, 215, 136, 34 }, { 217, 230, 255, 30 }, { 255, 245, 209, 34 }
    };
    const float interval = 2.1f;
    const float travel_time = 1.45f;
    int sequence = (int)(r->podium_time / interval);
    int rank, i;
    float phase, ease, target_z, target_y;

    if (sequence > 2) sequence = 2;
    rank = 2 - sequence;
    phase = (r->podium_time - (float)sequence * interval) / travel_time;
    ease = smooth01(phase);
    target_z = podium_z(rank);
    target_y = podium_height(rank) + 0.22f;

    BeginBlendMode(BLEND_ADDITIVE);
    for (i = 0; i < 3; i++) {
        float spread = (float)(i - 1);
        Vector3 source = {
            -2.45f,
            5.75f,
            target_z + spread * (3.2f * (1.0f - ease) + 0.75f * ease)
        };
        Vector3 target = {
            0.0f,
            target_y,
            target_z + spread * 0.36f * (1.0f - ease)
        };
        DrawCylinderEx(source, target, 0.045f, 0.58f, 10, colors[i]);
        DrawSphere(source, 0.13f, (Color){ 255, 238, 193, 230 });
    }
    EndBlendMode();
}

static void draw_sky(const Renderer *r)
{
    int k;
    float t = r->time;
    DrawRectangleGradientV(0, 0, r->iw, r->ih, PAL_SKY_TOP, PAL_SKY_BOTTOM);
    DrawCircleGradient((Vector2){ r->iw * 0.16f, r->ih * 0.10f },
                       r->ih * 0.60f,
                       (Color){ PAL_SUN.r, PAL_SUN.g, PAL_SUN.b, 140 },
                       (Color){ PAL_SUN.r, PAL_SUN.g, PAL_SUN.b, 0 });
    /* Rayos de luz entre las ramas */
    rlDisableBackfaceCulling();
    BeginBlendMode(BLEND_ADDITIVE);
    for (k = 0; k < 5; k++) {
        float x0 = r->iw * (0.02f + 0.17f * (float)k) + sinf(t * 0.07f + (float)k) * 8.0f;
        float w = r->iw * (0.05f + 0.02f * (float)(k % 3));
        float skew = r->ih * 0.55f;
        unsigned char a = (unsigned char)(10 + 8 * sinf(t * 0.2f + (float)k * 1.7f));
        Color c = { 255, 240, 190, a };
        DrawTriangle((Vector2){ x0, 0 }, (Vector2){ x0 + skew, (float)r->ih }, (Vector2){ x0 + w, 0 }, c);
        DrawTriangle((Vector2){ x0 + w, 0 }, (Vector2){ x0 + skew, (float)r->ih }, (Vector2){ x0 + skew + w, (float)r->ih }, c);
    }
    EndBlendMode();
    rlEnableBackfaceCulling();
}

static void blob_shadow(Vector3 p, float rx, float rz, unsigned char alpha)
{
    rlPushMatrix();
    rlTranslatef(p.x, p.y, p.z);
    rlScalef(rx, 1.0f, rz);
    DrawCylinder((Vector3){ 0, 0, 0 }, 1.0f, 1.0f, 0.012f, 10, (Color){ 20, 30, 18, alpha });
    rlPopMatrix();
}

/* Marcador de color para caracoles sin arte propio (para distinguir carriles). */
static void draw_lane_marker(const Renderer *r, int i, float x, float z, float y)
{
    const SnailInfo *info = snail_info(i);
    Color c = { info->rgb[0], info->rgb[1], info->rgb[2], 255 };
    (void)r;
    DrawCylinderEx((Vector3){ x - 0.55f, y, z + 0.35f }, (Vector3){ x - 0.55f, y + 0.55f, z + 0.35f }, 0.025f, 0.02f, 4, PAL_WOOD_C);
    DrawCube((Vector3){ x - 0.55f, y + 0.50f, z + 0.35f }, 0.22f, 0.14f, 0.02f, c);
}

/* PASE 1: mundo a baja resolucion */
static void draw_world_lowres(Renderer *r, Camera3D cam)
{
    int i;
    BeginTextureMode(r->rt);
    ClearBackground(r->podium_active ? (Color){ 11, 12, 22, 255 } : PAL_SKY_BOTTOM);
    if (!r->podium_active) draw_sky(r);
    BeginMode3D(cam);
        if (r->podium_active) {
            draw_podium_stage();
            draw_podium_stands(r);
        } else {
            env_draw_world(&r->env, &r->leaf, cam.position);
            leaf_draw(&r->leaf);
        }

        for (i = 0; i < NUM_CARACOLES; i++) {
            float x, z, y, gx, gy;
            if (r->podium_active) {
                int rank = podium_rank(r, i);
                if (rank >= 3 || rank < 3 - r->podium_visible) continue;
                Vector3 snail, gnome;
                podium_sprite_feet(r, i, &snail, &gnome);
                x = snail.x; y = snail.y; z = snail.z;
                gx = gnome.x; gy = gnome.y;
            } else {
                x = leaf_x_for_cm(&r->leaf, r->shown_cm[i]);
                z = leaf_lane_z(&r->leaf, i);
                y = leaf_height(&r->leaf, x, z);
                gx = r->racer[i].x;
                gy = leaf_height(&r->leaf, gx, z + DUENDE_DESPL_Z);
            }
            blob_shadow((Vector3){ x + 0.12f, y + 0.07f, z + 0.05f }, 0.55f, 0.28f, 120);
            blob_shadow((Vector3){ gx + 0.08f, gy + 0.07f, z + DUENDE_DESPL_Z + 0.04f }, 0.34f, 0.2f, 110);
            if (!r->podium_active &&
                (r->snail[i].desde_test || r->snail[i].es_placeholder))
                draw_lane_marker(r, i, x, z, y);
        }
        if (r->podium_active) draw_podium_lights(r);
        else env_draw_overlay(&r->env, &r->leaf, cam.position);
    EndMode3D();
    EndTextureMode();
}

static void blit_world(const Renderer *r)
{
    Rectangle src = { 0, 0, (float)r->rt.texture.width, -(float)r->rt.texture.height };
    Rectangle dst = { 0, 0, (float)(r->iw * r->pixel_scale), (float)(r->ih * r->pixel_scale) };
    DrawTexturePro(r->rt.texture, src, dst, (Vector2){ 0, 0 }, 0.0f, WHITE);
}

/* PASE 2: sprites a resolucion nativa, con profundidad del mundo */
static void draw_sprites_native(Renderer *r, Camera3D cam)
{
    int i;
    sprite_batch_clear(&r->batch);
    for (i = 0; i < NUM_CARACOLES; i++) {
        Vector3 pie, pie_g;
        if (r->podium_active) {
            int rank = podium_rank(r, i);
            if (rank >= 3 || rank < 3 - r->podium_visible) continue;
            podium_sprite_feet(r, i, &pie, &pie_g);
        } else {
            float x = leaf_x_for_cm(&r->leaf, r->shown_cm[i]);
            float z = leaf_lane_z(&r->leaf, i);
            float gx = r->racer[i].x;
            pie = (Vector3){ x, leaf_height(&r->leaf, x, z) + 0.02f, z };
            pie_g = (Vector3){ gx, leaf_height(&r->leaf, gx, z + DUENDE_DESPL_Z) + 0.02f,
                               z + DUENDE_DESPL_Z };
        }
        if (r->podium_active)
            snail_actor_queue_fixed(&r->snail[i], &r->batch, pie, ORIENT_FRENTE, 0,
                                    r->snail[i].estado, (int)floorf(r->snail[i].anim_t));
        else
            snail_actor_queue(&r->snail[i], &r->batch, cam, pie);
        race_gnome_queue(&r->racer[i], &r->batch, &r->set_carrera, i, pie_g);
    }
    if (r->podium_active)
        crowd_queue(&r->podium_crowd, &r->batch, &r->set_gradas);
    else
        crowd_queue(&r->crowd, &r->batch, &r->set_gradas);

    BeginMode3D(cam);
        /* a) solo profundidad: el mundo puede tapar sprites */
        rlColorMask(false, false, false, false);
        if (r->podium_active) {
            draw_podium_stage();
            draw_podium_stands(r);
        } else {
            leaf_draw(&r->leaf);
            env_draw_world(&r->env, &r->leaf, cam.position);
        }
        rlDrawRenderBatchActive();
        rlColorMask(true, true, true, true);
        /* b) sprites: prueba de profundidad SI, escritura NO, alfa premultiplicado */
        BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
        rlDisableDepthMask();
        sprite_batch_flush(&r->batch, cam);
        rlDrawRenderBatchActive();
        rlEnableDepthMask();
        EndBlendMode();
    EndMode3D();
}

static void draw_post(const Renderer *r)
{
    DrawTexturePro(r->vignette, (Rectangle){ 0, 0, (float)r->vignette.width, (float)r->vignette.height },
                   (Rectangle){ 0, 0, (float)r->win_w, (float)r->win_h }, (Vector2){ 0, 0 }, 0.0f, WHITE);
    DrawTexturePro(r->grain, (Rectangle){ 0, 0, r->win_w / 2.0f, r->win_h / 2.0f },
                   (Rectangle){ 0, 0, (float)r->win_w, (float)r->win_h }, (Vector2){ 0, 0 }, 0.0f, WHITE);
}

void renderer_draw_frame(Renderer *r)
{
    Camera3D cam = cam_get(&r->cam);
    draw_world_lowres(r, cam);
    blit_world(r);
    draw_sprites_native(r, cam);
    draw_post(r);
    draw_confetti(r);
}

void renderer_snail_state(Renderer *r, int caracol, SnailState s, float segundos)
{
    if (caracol >= 0 && caracol < NUM_CARACOLES) snail_actor_set_state(&r->snail[caracol], s, segundos);
}

void renderer_gnome_pose(Renderer *r, int caracol, CarreraPose p, float segundos)
{
    if (caracol >= 0 && caracol < NUM_CARACOLES) race_gnome_set_pose(&r->racer[caracol], p, segundos);
}

void renderer_crowd_mood(Renderer *r, CrowdMood m)
{
    crowd_set_mood(&r->crowd, m);
    crowd_set_mood(&r->podium_crowd, m);
}

void renderer_set_debug_bounds(Renderer *r, int enabled)
{
    sprite_batch_set_debug_bounds(&r->batch, enabled);
}

void renderer_show_podium(Renderer *r, const Ranking *ranking, int visible)
{
    int i;
    if (!r->podium_active) r->podium_time = 0.0f;
    for (i = 0; i < NUM_CARACOLES; i++) r->podium_ids[i] = ranking->ids[i];
    r->podium_visible = visible < 0 ? 0 : (visible > 3 ? 3 : visible);
    r->podium_active = 1;
}

void renderer_clear_podium(Renderer *r)
{
    r->podium_active = 0;
    r->podium_visible = 0;
    r->confetti_count = 0;
}
