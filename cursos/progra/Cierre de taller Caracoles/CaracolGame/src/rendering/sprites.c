#include "rendering/sprites.h"
#include "rendering/sprite_config.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "rlgl.h"

/* Fragment shader (GLSL 330). Usa el color del vertice como "color de
 * reemplazo" del magenta y su alfa como opacidad. Blanco = no recolorear. */
static const char *FS_SPRITE =
    "#version 330\n"
    "in vec2 fragTexCoord;\n"
    "in vec4 fragColor;\n"
    "uniform sampler2D texture0;\n"
    "out vec4 finalColor;\n"
    "void main()\n"
    "{\n"
    "    vec4 t = texture(texture0, fragTexCoord);\n"
    "    float a = t.a;\n"
    "    vec3 c = (a > 0.001) ? t.rgb / a : vec3(0.0);\n"
    "    bool keep = (fragColor.r > 0.999 && fragColor.g > 0.999 && fragColor.b > 0.999);\n"
    "    if (!keep) {\n"
    "        float m = clamp(min(c.r, c.b) - c.g, 0.0, 1.0);\n"
    "        m = clamp((m - 0.15) / 0.85, 0.0, 1.0);\n"
    "        c = clamp(c + m * (fragColor.rgb - vec3(1.0, 0.0, 1.0)), 0.0, 1.0);\n"
    "    }\n"
    "    finalColor = vec4(c * a, a) * fragColor.a;\n"
    "}\n";

/* ------------------------------------------------------------------ */

SpriteTex sprite_from_image(Image img, int placeholder)
{
    SpriteTex s;
    memset(&s, 0, sizeof s);
    if (img.data == NULL) return s;
    ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    ImageAlphaPremultiply(&img);
    s.tex = LoadTextureFromImage(img);
    UnloadImage(img);
    if (s.tex.id == 0) return s;
    GenTextureMipmaps(&s.tex);
    SetTextureFilter(s.tex, TEXTURE_FILTER_TRILINEAR);
    SetTextureWrap(s.tex, TEXTURE_WRAP_CLAMP);
    s.valido = 1;
    s.placeholder = placeholder;
    return s;
}

SpriteTex sprite_load_png(const char *ruta)
{
    SpriteTex vacio;
    Image img;
    memset(&vacio, 0, sizeof vacio);
    if (!FileExists(ruta)) return vacio;
    img = LoadImage(ruta);
    if (img.data == NULL) {
        TraceLog(LOG_WARNING, "SPRITE: no se pudo leer %s", ruta);
        return vacio;
    }
    if (img.width > SPRITE_MAX_LADO_PX || img.height > SPRITE_MAX_LADO_PX)
        TraceLog(LOG_WARNING, "SPRITE: %s mide %dx%d y supera el tope de %d px", ruta,
                 img.width, img.height, SPRITE_MAX_LADO_PX);
    return sprite_from_image(img, 0);
}

void sprite_unload(SpriteTex *s)
{
    if (s->valido) UnloadTexture(s->tex);
    memset(s, 0, sizeof *s);
}

/* ------------------------------------------------------------------ */

void sprite_batch_init(SpriteBatch *b)
{
    memset(b, 0, sizeof *b);
    b->shader = LoadShaderFromMemory(NULL, FS_SPRITE);
    b->shader_ok = (b->shader.id != 0 && b->shader.id != rlGetShaderIdDefault());
    if (!b->shader_ok)
        TraceLog(LOG_WARNING, "SPRITE: shader de recolor no disponible; los duendes saldran sin recolor");
}

void sprite_batch_free(SpriteBatch *b)
{
    if (b->shader_ok) UnloadShader(b->shader);
    b->shader_ok = 0;
}

void sprite_batch_clear(SpriteBatch *b) { b->n = 0; }

void sprite_batch_set_debug_bounds(SpriteBatch *b, int enabled)
{
    b->debug_bounds = enabled != 0;
}

void sprite_batch_add(SpriteBatch *b, const SpriteTex *t, Vector3 pie, float alto,
                      int espejo, Color recolor, float opacidad)
{
    SpriteCmd *c;
    if (!t->valido || b->n >= SPRITE_BATCH_MAX) return;
    c = &b->cmd[b->n++];
    c->tex = t->tex;
    c->pie = pie;
    c->alto = alto;
    c->ancho = alto * (float)t->tex.width / (float)t->tex.height;
    c->espejo = espejo;
    c->color = recolor;
    if (opacidad < 0.0f) opacidad = 0.0f;
    if (opacidad > 1.0f) opacidad = 1.0f;
    c->color.a = (unsigned char)(opacidad * 255.0f);
}

float sprite_camera_yaw_deg(Camera3D cam, Vector3 pos)
{
    return atan2f(cam.position.x - pos.x, cam.position.z - pos.z) * 57.29578f;
}

static int cmp_far_first(const void *a, const void *b)
{
    float da = ((const SpriteCmd *)a)->dist, db = ((const SpriteCmd *)b)->dist;
    return (da < db) - (da > db);          /* mayor distancia primero */
}

static void draw_one(const SpriteCmd *c, Camera3D cam)
{
    float yaw = sprite_camera_yaw_deg(cam, c->pie);
    float u0 = c->espejo ? 1.0f : 0.0f, u1 = c->espejo ? 0.0f : 1.0f;
    float hw = c->ancho * 0.5f;

    rlPushMatrix();
    rlTranslatef(c->pie.x, c->pie.y, c->pie.z);
    rlRotatef(yaw, 0.0f, 1.0f, 0.0f);
    rlSetTexture(c->tex.id);
    rlBegin(RL_QUADS);
        rlColor4ub(c->color.r, c->color.g, c->color.b, c->color.a);
        rlTexCoord2f(u0, 1.0f); rlVertex3f(-hw, 0.0f, 0.0f);
        rlTexCoord2f(u1, 1.0f); rlVertex3f( hw, 0.0f, 0.0f);
        rlTexCoord2f(u1, 0.0f); rlVertex3f( hw, c->alto, 0.0f);
        rlTexCoord2f(u0, 0.0f); rlVertex3f(-hw, c->alto, 0.0f);
    rlEnd();
    rlSetTexture(0);
    rlPopMatrix();
}

static void draw_bounds(const SpriteCmd *c, Camera3D cam)
{
    float yaw = sprite_camera_yaw_deg(cam, c->pie) * 0.01745329252f;
    float dx = cosf(yaw) * c->ancho * 0.5f;
    float dz = -sinf(yaw) * c->ancho * 0.5f;
    Vector3 p[4] = {
        { c->pie.x - dx, c->pie.y, c->pie.z - dz },
        { c->pie.x + dx, c->pie.y, c->pie.z + dz },
        { c->pie.x + dx, c->pie.y + c->alto, c->pie.z + dz },
        { c->pie.x - dx, c->pie.y + c->alto, c->pie.z - dz }
    };
    int i;
    for (i = 0; i < 4; i++) DrawLine3D(p[i], p[(i + 1) % 4], (Color){ 255, 70, 220, 255 });
}

void sprite_batch_flush(SpriteBatch *b, Camera3D cam)
{
    int i;
    for (i = 0; i < b->n; i++) {
        float dx = b->cmd[i].pie.x - cam.position.x;
        float dy = b->cmd[i].pie.y - cam.position.y;
        float dz = b->cmd[i].pie.z - cam.position.z;
        b->cmd[i].dist = dx * dx + dy * dy + dz * dz;
    }
    qsort(b->cmd, (size_t)b->n, sizeof(SpriteCmd), cmp_far_first);

    if (b->shader_ok) BeginShaderMode(b->shader);
    for (i = 0; i < b->n; i++) draw_one(&b->cmd[i], cam);
    if (b->shader_ok) EndShaderMode();
    if (b->debug_bounds)
        for (i = 0; i < b->n; i++) draw_bounds(&b->cmd[i], cam);
}
