#include "core/pacing.h"
#include "config.h"

Pacing pacing_default(void)
{
    Pacing p;
    p.intro         = 6.0f;
    p.roll_windup   = 0.55f;
    p.roll_reveal   = 0.45f;
    p.round_summary = 2.0f;
    p.sort_calc     = 3.5f;
    p.podium        = 9.0f;
    p.final_results = 6.0f;
    p.speed         = 1.0f;
    return p;
}

float pacing_roll_seconds(const Pacing *p)
{
    float s = p->speed > 0.05f ? p->speed : 0.05f;
    return (p->roll_windup + p->roll_reveal) / s;
}

float pacing_total_seconds(const Pacing *p)
{
    float s = p->speed > 0.05f ? p->speed : 0.05f;
    float por_ronda = (float)NUM_CARACOLES * (p->roll_windup + p->roll_reveal) + p->round_summary;
    return (p->intro + (float)NUM_RONDAS * por_ronda + p->sort_calc +
            p->podium + p->final_results) / s;
}
