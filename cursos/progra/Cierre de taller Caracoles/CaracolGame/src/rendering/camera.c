#include "rendering/camera.h"
#include "rendering/palette.h"

#include <math.h>

#define DEG2RADF 0.01745329252f

/* Distancia necesaria para que `half_width` unidades entren a lo ancho. */
static float fit_distance(float half_width, float fov_deg, float aspect)
{
    float t = tanf(fov_deg * 0.5f * DEG2RADF) * aspect;
    return half_width / (t > 0.1f ? t : 0.1f);
}

static void pose_from(Vector3 target, float dist, float elev_deg, float yaw_deg,
                      Vector3 *pos)
{
    float e = elev_deg * DEG2RADF, y = yaw_deg * DEG2RADF;
    pos->x = target.x + dist * cosf(e) * sinf(y);
    pos->y = target.y + dist * sinf(e);
    pos->z = target.z + dist * cosf(e) * cosf(y);
}

static void compute_goal(CameraRig *c, const Leaf *leaf, float aspect)
{
    float fov, dist;
    Vector3 tgt;

    switch (c->shot) {
    case SHOT_PACK: {
        float x_min = c->focus_back_x - 1.8f;
        float x_max = c->focus_x + 3.2f;
        float half;
        if (x_min < leaf->x_start - 1.6f) x_min = leaf->x_start - 1.6f;
        if (x_max < x_min + 6.0f) x_max = x_min + 6.0f;
        if (x_max > leaf->x_finish + 1.5f) x_max = leaf->x_finish + 1.5f;
        half = (x_max - x_min) * 0.5f;
        fov = 36.0f;
        tgt = (Vector3){ (x_min + x_max) * 0.5f, 0.35f, 0.0f };
        dist = fit_distance(half + 0.8f, fov, aspect);
        pose_from(tgt, dist, 25.0f, 8.0f, &c->g_pos);
        break;
    }
    case SHOT_LANE: {
        fov = 30.0f;
        tgt = (Vector3){ c->focus_x + 0.6f, 0.35f, c->focus_z * 0.7f };
        dist = 6.0f;
        pose_from(tgt, dist, 17.0f, 8.0f, &c->g_pos);
        break;
    }
    case SHOT_FINISH:
        fov = 32.0f;
        tgt = (Vector3){ leaf->x_finish - 0.8f, 0.5f, 0.0f };
        dist = 8.5f;
        pose_from(tgt, dist, 20.0f, -12.0f, &c->g_pos);
        break;
    case SHOT_START:
        fov = 38.0f;
        tgt = (Vector3){ leaf->x_start + 1.8f, 0.45f, 0.0f };
        dist = 8.0f;
        pose_from(tgt, dist, 11.0f, -90.0f, &c->g_pos);
        break;
    case SHOT_TRACKING:
        fov = 34.0f;
        tgt = (Vector3){ c->focus_x + 0.1f, 0.42f, c->focus_z };
        dist = 7.6f;
        pose_from(tgt, dist, 13.0f, 64.0f, &c->g_pos);
        break;
    case SHOT_PODIUM:
        fov = 44.0f;
        tgt = (Vector3){ 0.0f, 1.8f, 0.0f };
        dist = 10.2f;
        pose_from(tgt, dist, 16.0f, 90.0f, &c->g_pos);
        break;
    case SHOT_OVERVIEW:
    default:
        fov = 38.0f;
        tgt = (Vector3){ 0.0f, 0.2f, -0.6f };
        dist = fit_distance(leaf->half_len + 1.0f, fov, aspect);
        pose_from(tgt, dist, 27.0f, 0.0f, &c->g_pos);
        break;
    }
    if (c->yaw_offset != 0.0f) {          /* gira la camara alrededor del punto de mira */
        float a = c->yaw_offset * DEG2RADF, dx = c->g_pos.x - tgt.x, dz = c->g_pos.z - tgt.z;
        c->g_pos.x = tgt.x + dx * cosf(a) + dz * sinf(a);
        c->g_pos.z = tgt.z - dx * sinf(a) + dz * cosf(a);
    }
    c->g_target = tgt;
    c->g_fov = fov;
}

void cam_init(CameraRig *c, const Leaf *leaf, float aspect)
{
    c->shot = SHOT_OVERVIEW;
    c->time = 0.0f;
    c->trauma = 0.0f;
    c->yaw_offset = 0.0f;
    c->focus_x = leaf->x_start;
    c->focus_back_x = leaf->x_start;
    c->focus_lane = 2;
    c->focus_z = leaf_lane_z(leaf, c->focus_lane);
    c->cut_pending = 0;
    compute_goal(c, leaf, aspect);
    c->pos = c->g_pos;           /* arranca ya en su sitio */
    c->target = c->g_target;
    c->fov = c->g_fov;
}

void cam_set_shot(CameraRig *c, ShotId s)
{
    if (s >= 0 && s < SHOT_COUNT && c->shot != s) {
        c->shot = s;
        c->cut_pending = 1;
    }
}

void cam_set_shot_smooth(CameraRig *c, ShotId s)
{
    if (s >= 0 && s < SHOT_COUNT && c->shot != s) {
        c->shot = s;
        c->cut_pending = 0;
    }
}

void cam_shake(CameraRig *c, float amount)
{
    c->trauma = pal_clampf(c->trauma + amount, 0.0f, 1.0f);
}

void cam_update(CameraRig *c, const Leaf *leaf, float aspect,
                float focus_x, float focus_back_x, int focus_lane, float dt)
{
    float k_pos = 1.0f - expf(-4.2f * dt);
    float k_fov = 1.0f - expf(-3.8f * dt);
    float k_focus = 1.0f - expf(-7.0f * dt);
    float focus_z = leaf_lane_z(leaf, focus_lane);

    c->time += dt;
    if (c->cut_pending) {
        c->focus_x = focus_x;
        c->focus_back_x = focus_back_x;
        c->focus_z = focus_z;
    } else {
        c->focus_x += (focus_x - c->focus_x) * k_focus;
        c->focus_back_x += (focus_back_x - c->focus_back_x) * k_focus;
        c->focus_z += (focus_z - c->focus_z) * k_focus;
    }
    c->focus_lane = focus_lane;
    compute_goal(c, leaf, aspect);

    if (c->cut_pending) {
        c->pos = c->g_pos;
        c->target = c->g_target;
        c->fov = c->g_fov;
        c->cut_pending = 0;
    } else {
        c->pos.x += (c->g_pos.x - c->pos.x) * k_pos;
        c->pos.y += (c->g_pos.y - c->pos.y) * k_pos;
        c->pos.z += (c->g_pos.z - c->pos.z) * k_pos;
        c->target.x += (c->g_target.x - c->target.x) * k_pos;
        c->target.y += (c->g_target.y - c->target.y) * k_pos;
        c->target.z += (c->g_target.z - c->target.z) * k_pos;
        c->fov += (c->g_fov - c->fov) * k_fov;
    }

    c->trauma -= 1.4f * dt;
    if (c->trauma < 0.0f) c->trauma = 0.0f;
}

Camera3D cam_get(const CameraRig *c)
{
    Camera3D cam;
    float t = c->time;
    float s = c->trauma * c->trauma;
    Vector3 off = {
        0.12f * sinf(t * 0.37f) + s * 0.30f * sinf(t * 47.0f),
        0.06f * sinf(t * 0.51f) + s * 0.30f * sinf(t * 61.0f + 1.3f),
        0.0f
    };
    cam.position = (Vector3){ c->pos.x + off.x, c->pos.y + off.y, c->pos.z };
    cam.target   = (Vector3){ c->target.x + off.x * 0.5f, c->target.y, c->target.z };
    cam.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    cam.fovy = c->fov;
    cam.projection = CAMERA_PERSPECTIVE;
    return cam;
}

const char *cam_shot_name(ShotId s)
{
    switch (s) {
    case SHOT_OVERVIEW: return "General";
    case SHOT_PACK:     return "Pelotón";
    case SHOT_LANE:     return "Carril";
    case SHOT_FINISH:   return "Meta";
    case SHOT_START:    return "Salida";
    case SHOT_TRACKING: return "Seguimiento";
    case SHOT_PODIUM:   return "Podio";
    default:            return "?";
    }
}
