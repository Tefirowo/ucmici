/*
 * random.h - Generador pseudoaleatorio propio y semillas.
 *
 * Por que no rand(): su salida cambia entre libc (glibc vs MinGW), asi que
 * "misma semilla => mismos resultados" fallaria entre Linux y Windows.
 * Aqui se usa SplitMix64, determinista en cualquier plataforma C99.
 */
#ifndef CORE_RANDOM_H
#define CORE_RANDOM_H

#include <stdint.h>
#include <stddef.h>

typedef struct { uint64_t state; } Rng;

void     rng_seed(Rng *r, uint64_t seed);
uint64_t rng_next(Rng *r);
/* Entero uniforme en [lo, hi] (ambos incluidos), sin sesgo de modulo. */
int      rng_range(Rng *r, int lo, int hi);

/* Flotante uniforme en [0,1). SOLO para decoracion/visuales: la logica de
 * carrera nunca debe usarlo. */
double   rng_unit(Rng *r);

/* Semilla automatica: AAAAMMDDhhmmss * 1000 + milisegundos de reloj.
 * Llamar UNA vez por partida. */
uint64_t seed_from_clock(void);

typedef enum {
    SEED_OK = 0,
    SEED_VACIA,
    SEED_NO_NUMERICA,
    SEED_DEMASIADO_GRANDE   /* no cabe en 64 bits */
} SeedParseResult;

/* Acepta solo digitos decimales (se ignoran espacios en los extremos). */
SeedParseResult seed_parse(const char *texto, uint64_t *salida);
const char     *seed_parse_mensaje(SeedParseResult r);
void            seed_format(uint64_t seed, char *buf, size_t n);

#endif
