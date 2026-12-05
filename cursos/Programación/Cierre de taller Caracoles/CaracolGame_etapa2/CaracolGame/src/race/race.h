/*
 * race.h - MOTOR MATEMATICO de la carrera (sin graficos, sin audio).
 *
 * Cumple Reglas 1-4 del PDF y el requisito 6 ("arreglos paralelos"):
 *   nombres[i], distancias[i], tiempos[i]  describen al caracol del carril i.
 *
 * Principios de diseno:
 *  - Cada tirada ocurre SOLO cuando alguien llama race_roll(). La animacion
 *    (duende) decide CUANDO llamarla, nunca QUE valor sale.
 *  - Pausar, repetir una animacion o redibujar no puede generar tiradas:
 *    race_roll() rechaza llamadas fuera de orden o repetidas.
 *  - Dos flujos aleatorios independientes (avances y tiempos), ambos
 *    derivados de la misma semilla. Cambiar la politica de tiempos jamas
 *    altera los avances.
 */
#ifndef RACE_RACE_H
#define RACE_RACE_H

#include <stdint.h>
#include "config.h"
#include "core/random.h"

typedef struct {
    uint64_t seed;
    Rng      rng_avance;     /* flujo 1: avances 1..10 cm            */
    Rng      rng_tiempo;     /* flujo 2: minutos por ronda (20..30)  */

    /* ---- Arreglos paralelos (indice = carril, fijo durante la carrera) ---- */
    char nombres[NUM_CARACOLES][NOMBRE_LEN];
    int  distancias[NUM_CARACOLES];   /* acumulado en cm      */
    int  tiempos[NUM_CARACOLES];      /* acumulado en minutos */

    /* ---- Historial para mostrar/verificar cada operacion ---- */
    int  avances[NUM_RONDAS][NUM_CARACOLES];
    int  tiempos_ronda[NUM_RONDAS][NUM_CARACOLES];

    int  ronda_actual;   /* 0..NUM_RONDAS-1 en curso; NUM_RONDAS = terminada */
    int  siguiente;      /* proximo carril que debe tirar (0..NUM_CARACOLES-1) */
} Race;

typedef enum {
    RACE_OK = 0,
    RACE_ERR_ARG,        /* puntero nulo o carril fuera de rango            */
    RACE_ERR_TERMINADA,  /* ya se jugaron las 5 rondas                      */
    RACE_ERR_ORDEN       /* no le toca a ese caracol (tirada repetida/salto) */
} RaceStatus;

/* Resultado de UNA tirada: todo lo que la interfaz necesita para mostrar
 * "Tirada / Distancia anterior / Operacion / Acumulada". */
typedef struct {
    int ronda;            /* 1..NUM_RONDAS                       */
    int caracol;          /* carril 0..NUM_CARACOLES-1           */
    int avance;           /* tirada del duende, 1..10 cm         */
    int distancia_previa; /* cm antes de sumar                   */
    int distancia_nueva;  /* previa + avance                     */
    int tiempo_ronda;     /* minutos de esta ronda               */
    int tiempo_acumulado; /* minutos totales del caracol         */
    int ronda_completa;   /* 1 si esta fue la ultima tirada de la ronda */
} RollResult;

void       race_init(Race *r, uint64_t seed);
RaceStatus race_roll(Race *r, int caracol, RollResult *out);
RaceStatus race_roll_next(Race *r, RollResult *out);   /* tira al que corresponde */
int        race_finished(const Race *r);
/* Carril con mayor distancia acumulada ahora (desempata por menor tiempo,
 * luego por menor carril). Solo para resaltar en la interfaz. */
int        race_leader(const Race *r);
/* Distancia acumulada de un carril al cierre de la ronda (1-based). */
int        race_distance_after_round(const Race *r, int ronda, int caracol);
const char *race_status_text(RaceStatus s);

#endif
