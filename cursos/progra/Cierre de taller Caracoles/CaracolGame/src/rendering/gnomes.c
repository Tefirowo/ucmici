#include "rendering/gnomes.h"
#include "rendering/placeholders.h"
#include "rendering/sprite_config.h"
#include "race/snail.h"
#include "core/assets.h"

#include <math.h>
#include <string.h>

static const char *GRADAS_POSES[GP_COUNT]   = { "mirando", "espectante", "depie", "ap1", "ap2" };
static const char *CARRERA_POSES[RP_COUNT]  = { "calculando", "tirando", "feliz", "triste" };

/* Carga assets/duendes/<carpeta>/variante_<n>/ para n = 1..GNOME_MAX_VARIANTES */
static void load_set(GnomeSet *s, const char *carpeta, const char *const *poses, int n_poses,
                     int kind, int n_placeholder_variants)
{
    int n, p, v;
    memset(s, 0, sizeof *s);
    s->n_poses = n_poses;

    for (n = 1; n <= 99 && s->n_var < GNOME_MAX_VARIANTES; n++) {
        GnomeVariant *gv = &s->var[s->n_var];
        int found = 0;
        if (!assets_dir_exists("duendes/%s/variante_%d", carpeta, n)) continue;
        for (p = 0; p < n_poses; p++) {
            gv->pose[p] = sprite_load_png(assets_path("duendes/%s/variante_%d/%s.png", carpeta, n, poses[p]));
            if (gv->pose[p].valido) found++;
        }
        if (found == 0) continue;                      /* carpeta vacia: se ignora */
        for (p = 0; p < n_poses; p++) {                /* poses faltantes */
            if (gv->pose[p].valido) continue;
            if (p > 0 && gv->pose[0].valido) {
                gv->pose[p] = gv->pose[0];             /* comparte la textura (no se libera dos veces: ver unload) */
                gv->pose[p].placeholder = 2;           /* 2 = alias de pose 0 */
            } else {
                gv->pose[p] = sprite_from_image(placeholder_gnome_image(kind, p, s->n_var), 1);
            }
        }
        TraceLog(LOG_INFO, "DUENDES %s: variante_%d cargada (%d de %d PNG)", carpeta, n, found, n_poses);
        s->n_var++;
    }
    if (s->n_var == 0) {
        for (v = 0; v < n_placeholder_variants; v++)
            for (p = 0; p < n_poses; p++)
                s->var[v].pose[p] = sprite_from_image(placeholder_gnome_image(kind, p, v), 1);
        s->n_var = n_placeholder_variants;
        s->es_placeholder = 1;
        TraceLog(LOG_INFO, "DUENDES %s: sin arte, usando %d variante(s) placeholder", carpeta, n_placeholder_variants);
    }
}

void gnome_set_load_gradas(GnomeSet *s)  { load_set(s, "gradas",  GRADAS_POSES,  GP_COUNT, PH_GRADAS, 4); }
void gnome_set_load_carrera(GnomeSet *s) { load_set(s, "carrera", CARRERA_POSES, RP_COUNT, PH_CARRERA, 1); }

void gnome_set_unload(GnomeSet *s)
{
    int v, p;
    for (v = 0; v < s->n_var; v++)
        for (p = 0; p < s->n_poses; p++) {
            if (s->var[v].pose[p].placeholder == 2) continue;   /* alias: lo libera la pose 0 */
            sprite_unload(&s->var[v].pose[p]);
        }
    memset(s, 0, sizeof *s);
}

/* ------------------------------------------------------------------ */

void race_gnome_init(RaceGnome *g, float x)
{
    g->pose = RP_CALCULANDO;
    g->restante = 0.0f;
    g->x = x;
    g->bob = 0.0f;
}

void race_gnome_set_pose(RaceGnome *g, CarreraPose p, float seconds)
{
    g->pose = p;
    g->restante = seconds;
}

void race_gnome_update(RaceGnome *g, float dt, float x_objetivo)
{
    g->x += (x_objetivo - g->x) * (1.0f - expf(-5.0f * dt));
    g->bob += dt;
    if (g->restante > 0.0f) {
        g->restante -= dt;
        if (g->restante <= 0.0f) { g->pose = RP_CALCULANDO; g->restante = 0.0f; }
    }
}

void race_gnome_queue(const RaceGnome *g, SpriteBatch *b, const GnomeSet *set,
                      int id_caracol, Vector3 pie)
{
    const SnailInfo *info = snail_info(id_caracol);
    const GnomeVariant *v;
    Color color = WHITE;
    float salto = 0.0f;
    if (set->n_var == 0) return;
    v = &set->var[id_caracol % set->n_var];
    if (info != NULL) color = (Color){ info->rgb[0], info->rgb[1], info->rgb[2], 255 };
    if (g->pose == RP_FELIZ) salto = 0.10f * fabsf(sinf(g->bob * 7.0f));
    else if (g->pose == RP_CALCULANDO) salto = 0.012f * sinf(g->bob * 3.0f);
    pie.y += salto;
    sprite_batch_add(b, &v->pose[g->pose], pie, SPRITE_ALTO_DUENDE, 0, color, 1.0f);
}
