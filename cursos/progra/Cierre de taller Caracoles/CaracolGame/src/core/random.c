#include "core/random.h"

#include <stdio.h>
#include <time.h>
#include <ctype.h>
#include <string.h>

void rng_seed(Rng *r, uint64_t seed) { r->state = seed; }

uint64_t rng_next(Rng *r)
{
    uint64_t z;
    r->state += 0x9E3779B97F4A7C15ULL;
    z = r->state;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

int rng_range(Rng *r, int lo, int hi)
{
    uint64_t span, threshold, x;
    if (hi <= lo) return lo;
    span = (uint64_t)((int64_t)hi - (int64_t)lo + 1);
    threshold = ((uint64_t)0 - span) % span;   /* rechazo: elimina el sesgo */
    do { x = rng_next(r); } while (x < threshold);
    return lo + (int)(x % span);
}

double rng_unit(Rng *r)
{
    return (double)(rng_next(r) >> 11) * (1.0 / 9007199254740992.0);
}

uint64_t seed_from_clock(void)
{
    time_t t = time(NULL);
    struct tm *lt = localtime(&t);
    uint64_t fecha, ms = 0;
    clock_t c = clock();

    if (lt != NULL) {
        fecha = (uint64_t)(lt->tm_year + 1900);
        fecha = fecha * 100 + (uint64_t)(lt->tm_mon + 1);
        fecha = fecha * 100 + (uint64_t)lt->tm_mday;
        fecha = fecha * 100 + (uint64_t)lt->tm_hour;
        fecha = fecha * 100 + (uint64_t)lt->tm_min;
        fecha = fecha * 100 + (uint64_t)lt->tm_sec;
    } else {
        fecha = (uint64_t)t;
    }
    /* C99 no tiene reloj de pared sub-segundo portable; clock() es el
     * unico componente fraccional disponible sin depender de la plataforma. */
    if (c != (clock_t)-1)
        ms = ((uint64_t)c * 1000u / (uint64_t)CLOCKS_PER_SEC) % 1000u;
    return fecha * 1000u + ms;
}

SeedParseResult seed_parse(const char *texto, uint64_t *salida)
{
    const char *p, *fin, *q;
    uint64_t v = 0;

    if (texto == NULL) return SEED_VACIA;
    p = texto;
    while (*p && isspace((unsigned char)*p)) p++;
    fin = p + strlen(p);
    while (fin > p && isspace((unsigned char)fin[-1])) fin--;
    if (fin == p) return SEED_VACIA;

    for (q = p; q < fin; q++)
        if (*q < '0' || *q > '9') return SEED_NO_NUMERICA;

    for (q = p; q < fin; q++) {
        uint64_t d = (uint64_t)(*q - '0');
        if (v > (UINT64_MAX - d) / 10u) return SEED_DEMASIADO_GRANDE;
        v = v * 10u + d;
    }
    if (salida) *salida = v;
    return SEED_OK;
}

const char *seed_parse_mensaje(SeedParseResult r)
{
    switch (r) {
    case SEED_OK:               return "Semilla valida.";
    case SEED_VACIA:            return "La semilla esta vacia.";
    case SEED_NO_NUMERICA:      return "La semilla solo puede contener digitos 0-9.";
    case SEED_DEMASIADO_GRANDE: return "La semilla es demasiado grande (maximo 18446744073709551615).";
    }
    return "Semilla invalida.";
}

void seed_format(uint64_t seed, char *buf, size_t n)
{
    snprintf(buf, n, "%llu", (unsigned long long)seed);
}
