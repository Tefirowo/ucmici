#include "rendering/crowd.h"
#include "rendering/palette.h"
#include "rendering/sprite_config.h"
#include "core/random.h"

#include <math.h>
#include <string.h>

const char *crowd_mood_name(CrowdMood m)
{
    static const char *n[CROWD_COUNT] = { "mirando", "espectante", "aplauso", "celebracion" };
    return (m >= 0 && m < CROWD_COUNT) ? n[m] : "?";
}

void crowd_init(Crowd *c, const Environment *env, int n_variantes)
{
    Rng r;
    int i;
    memset(c, 0, sizeof *c);
    rng_seed(&r, 0xFA11A5ULL);                  /* semilla FIJA de decoracion */
    if (n_variantes < 1) n_variantes = 1;
    for (i = 0; i < env->n_slots; i++) {
        Spectator *s;
        if (rng_unit(&r) > 0.80) continue;      /* ~20 % de asientos vacios */
        s = &c->s[c->n++];
        s->pos = env->slots[i].pos;
        s->variante = (int)(rng_unit(&r) * n_variantes) % n_variantes;
        s->color_idx = (int)(rng_unit(&r) * PAL_TORSOS_COUNT) % PAL_TORSOS_COUNT;
        s->fase = (float)rng_unit(&r);
        s->vel = (float)rng_unit(&r);
        s->retraso = 0.55f * (float)rng_unit(&r);
        s->escala = 0.92f + 0.16f * (float)rng_unit(&r);
        s->estilo = (rng_unit(&r) < 0.42) ? 1 : 0;
    }
    c->mood = c->mood_prev = CROWD_MIRANDO;
    c->mood_t = 99.0f;
}

void crowd_set_mood(Crowd *c, CrowdMood m)
{
    if (m == c->mood) return;
    c->mood_prev = c->mood;
    c->mood = m;
    c->mood_t = 0.0f;
}

void crowd_update(Crowd *c, float dt)
{
    c->t += dt;
    c->mood_t += dt;
}

void crowd_queue(const Crowd *c, SpriteBatch *b, const GnomeSet *set)
{
    int i;
    if (set->n_var == 0) return;
    for (i = 0; i < c->n; i++) {
        const Spectator *s = &c->s[i];
        const GnomeVariant *v = &set->var[s->variante % set->n_var];
        CrowdMood m = (c->mood_t >= s->retraso) ? c->mood : c->mood_prev;
        Vector3 pie = s->pos;
        float escala = s->escala;
        int pose = GP_MIRANDO;
        float ph = c->t * (3.0f + 1.5f * s->vel) + s->fase * 6.2832f;

        switch (m) {
        case CROWD_ESPECTANTE:
            pose = GP_ESPECTANTE;
            pie.y += 0.015f * (1.0f + sinf(ph * 1.3f));
            break;
        case CROWD_APLAUSO:
            pose = (fmodf(c->t * (3.2f + 1.2f * s->vel) + s->fase, 1.0f) < 0.5f) ? GP_AP1 : GP_AP2;
            break;
        case CROWD_CELEBRACION:
            if (s->estilo == 0) {
                pose = (fmodf(c->t * (4.0f + 1.4f * s->vel) + s->fase, 1.0f) < 0.5f) ? GP_AP1 : GP_AP2;
                pie.y += 0.04f * fabsf(sinf(ph * 0.8f));
            } else {
                pose = GP_DEPIE;
                pie.y += 0.14f * fabsf(sinf(ph * 0.9f));
            }
            break;
        case CROWD_MIRANDO:
        default:
            pose = GP_MIRANDO;
            pie.y += 0.006f * sinf(c->t * 1.2f + s->fase * 6.2832f);
            break;
        }
        sprite_batch_add(b, &v->pose[pose], pie, SPRITE_ALTO_GRADAS * escala, 0,
                         PAL_TORSOS[s->color_idx], 1.0f);
    }
}
