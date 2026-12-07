#include "race/race.h"
#include "race/snail.h"

#include <string.h>

/* El flujo de tiempos se siembra con la semilla XOR esta constante:
 * distinto del de avances, pero igualmente reproducible. */
#define TIME_STREAM_XOR 0xD1B54A32D192ED03ULL

void race_init(Race *r, uint64_t seed)
{
    int i;
    memset(r, 0, sizeof *r);
    r->seed = seed;
    rng_seed(&r->rng_avance, seed);
    rng_seed(&r->rng_tiempo, seed ^ TIME_STREAM_XOR);
    for (i = 0; i < NUM_CARACOLES; i++) {
        strncpy(r->nombres[i], snail_info(i)->nombre, NOMBRE_LEN - 1);
        r->nombres[i][NOMBRE_LEN - 1] = '\0';
    }
}

RaceStatus race_roll(Race *r, int caracol, RollResult *out)
{
    int ronda, avance, minutos, previa;

    if (r == NULL || caracol < 0 || caracol >= NUM_CARACOLES) return RACE_ERR_ARG;
    if (r->ronda_actual >= NUM_RONDAS)                        return RACE_ERR_TERMINADA;
    if (caracol != r->siguiente)                              return RACE_ERR_ORDEN;

    ronda   = r->ronda_actual;
    avance  = rng_range(&r->rng_avance, AVANCE_MIN_CM,   AVANCE_MAX_CM);   /* Regla 3 */
    minutos = rng_range(&r->rng_tiempo, TIEMPO_RONDA_MIN, TIEMPO_RONDA_MAX);
    previa  = r->distancias[caracol];

    r->avances[ronda][caracol]       = avance;
    r->tiempos_ronda[ronda][caracol] = minutos;
    r->distancias[caracol]           = previa + avance;                     /* Regla 4 */
    r->tiempos[caracol]             += minutos;

    if (out != NULL) {
        out->ronda            = ronda + 1;
        out->caracol          = caracol;
        out->avance           = avance;
        out->distancia_previa = previa;
        out->distancia_nueva  = r->distancias[caracol];
        out->tiempo_ronda     = minutos;
        out->tiempo_acumulado = r->tiempos[caracol];
        out->ronda_completa   = 0;
    }

    r->siguiente++;
    if (r->siguiente == NUM_CARACOLES) {
        r->siguiente = 0;
        r->ronda_actual++;
        if (out != NULL) out->ronda_completa = 1;
    }
    return RACE_OK;
}

RaceStatus race_roll_next(Race *r, RollResult *out)
{
    if (r == NULL) return RACE_ERR_ARG;
    return race_roll(r, r->siguiente, out);
}

int race_finished(const Race *r) { return r->ronda_actual >= NUM_RONDAS; }

int race_leader(const Race *r)
{
    int i, best = 0;
    for (i = 1; i < NUM_CARACOLES; i++) {
        if (r->distancias[i] > r->distancias[best] ||
            (r->distancias[i] == r->distancias[best] && r->tiempos[i] < r->tiempos[best]))
            best = i;
    }
    return best;
}

int race_distance_after_round(const Race *r, int ronda, int caracol)
{
    int k, suma = 0;
    if (ronda < 1 || ronda > NUM_RONDAS || caracol < 0 || caracol >= NUM_CARACOLES) return -1;
    for (k = 0; k < ronda; k++) suma += r->avances[k][caracol];
    return suma;
}

const char *race_status_text(RaceStatus s)
{
    switch (s) {
    case RACE_OK:            return "OK";
    case RACE_ERR_ARG:       return "Argumento invalido";
    case RACE_ERR_TERMINADA: return "La carrera ya termino";
    case RACE_ERR_ORDEN:     return "Tirada fuera de orden o repetida";
    }
    return "?";
}
