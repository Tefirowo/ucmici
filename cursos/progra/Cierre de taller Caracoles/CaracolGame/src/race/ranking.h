/*
 * ranking.h - Ordenamiento BUBBLE SORT sobre arreglos paralelos.
 *
 * Requisitos del PDF cubiertos aqui:
 *   Req. 6 y 7: nombres/distancias/tiempos juntos y ordenados SIN perder la
 *               correspondencia (cada intercambio mueve TODOS los arreglos).
 *   Regla 5   : orden de mayor a menor distancia.
 *   Regla 6   : empate -> gana el menor tiempo.
 * Extension propia: si distancia Y tiempo son iguales se conserva el orden
 * original (la burbuja solo intercambia con comparacion ESTRICTA, es estable).
 */
#ifndef RACE_RANKING_H
#define RACE_RANKING_H

#include "config.h"
#include "race/race.h"

#define SORT_MAX_SWAPS (NUM_CARACOLES * (NUM_CARACOLES - 1) / 2)

/* Traza opcional del algoritmo, para animar "Se ejecuta Bubble Sort". */
typedef struct {
    int pasadas;
    int intercambios;
    int pos_a[SORT_MAX_SWAPS];   /* cada intercambio fue entre pos_a[k] y pos_a[k]+1 */
} SortTrace;

typedef enum {
    DESEMPATE_NINGUNO = 0,    /* distancias distintas con el siguiente           */
    DESEMPATE_POR_TIEMPO,     /* misma distancia, distinto tiempo (Regla 6)      */
    DESEMPATE_EMPATE_TOTAL    /* misma distancia y mismo tiempo: sin desempate   */
} Desempate;

typedef struct {
    /* Arreglos paralelos ORDENADOS (indice = posicion-1) */
    char nombres[NUM_CARACOLES][NOMBRE_LEN];
    int  distancias[NUM_CARACOLES];
    int  tiempos[NUM_CARACOLES];
    int  ids[NUM_CARACOLES];            /* carril original del caracol */

    /* Datos derivados para la presentacion */
    int       diferencia[NUM_CARACOLES];       /* cm detras del 1er lugar     */
    Desempate desempate[NUM_CARACOLES];        /* relacion posicion i con i+1 */
    int       cantidad_campeones;              /* >1 si hay empate total en 1o */
    SortTrace traza;
} Ranking;

/* Criterio: devuelve 1 si A debe ir DESPUES de B. */
int ranking_a_va_despues(int dist_a, int tiempo_a, int dist_b, int tiempo_b);

/* Bubble Sort explicito, firma al estilo del PDF (ordenarBurbuja) pero
 * con tiempos e ids. trace puede ser NULL. */
void ranking_bubble_sort(char nombres[][NOMBRE_LEN], int distancias[],
                         int tiempos[], int ids[], int n, SortTrace *trace);

/* Copia los arreglos de la carrera (que NO se alteran), ordena la copia
 * con ranking_bubble_sort() y calcula los datos derivados. */
void ranking_from_race(const Race *r, Ranking *out);

/* 1 si el ranking cumple el criterio completo (para pruebas/verificacion). */
int  ranking_is_sorted(const Ranking *k);

#endif
