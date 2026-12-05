#include "race/ranking.h"

#include <string.h>

int ranking_a_va_despues(int dist_a, int tiempo_a, int dist_b, int tiempo_b)
{
    if (dist_a != dist_b) return dist_a < dist_b;   /* menos distancia -> mas abajo */
    return tiempo_a > tiempo_b;                     /* empate: mas tiempo -> mas abajo */
}

/* Intercambia la posicion i con j en TODOS los arreglos paralelos. */
static void intercambiar(char nombres[][NOMBRE_LEN], int distancias[],
                         int tiempos[], int ids[], int i, int j)
{
    char tmp_nombre[NOMBRE_LEN];
    int  tmp;

    memcpy(tmp_nombre, nombres[i], NOMBRE_LEN);
    memcpy(nombres[i], nombres[j], NOMBRE_LEN);
    memcpy(nombres[j], tmp_nombre, NOMBRE_LEN);

    tmp = distancias[i]; distancias[i] = distancias[j]; distancias[j] = tmp;
    tmp = tiempos[i];    tiempos[i]    = tiempos[j];    tiempos[j]    = tmp;
    tmp = ids[i];        ids[i]        = ids[j];        ids[j]        = tmp;
}

void ranking_bubble_sort(char nombres[][NOMBRE_LEN], int distancias[],
                         int tiempos[], int ids[], int n, SortTrace *trace)
{
    int i, j, hubo_cambio;

    if (trace != NULL) memset(trace, 0, sizeof *trace);

    for (i = 0; i < n - 1; i++) {
        hubo_cambio = 0;
        for (j = 0; j < n - 1 - i; j++) {
            if (ranking_a_va_despues(distancias[j],     tiempos[j],
                                     distancias[j + 1], tiempos[j + 1])) {
                intercambiar(nombres, distancias, tiempos, ids, j, j + 1);
                hubo_cambio = 1;
                if (trace != NULL && trace->intercambios < SORT_MAX_SWAPS)
                    trace->pos_a[trace->intercambios] = j;
                if (trace != NULL) trace->intercambios++;
            }
        }
        if (trace != NULL) trace->pasadas++;
        if (!hubo_cambio) break;      /* ya esta ordenado */
    }
}

void ranking_from_race(const Race *r, Ranking *k)
{
    int i;

    memset(k, 0, sizeof *k);
    memcpy(k->nombres,    r->nombres,    sizeof k->nombres);
    memcpy(k->distancias, r->distancias, sizeof k->distancias);
    memcpy(k->tiempos,    r->tiempos,    sizeof k->tiempos);
    for (i = 0; i < NUM_CARACOLES; i++) k->ids[i] = i;

    ranking_bubble_sort(k->nombres, k->distancias, k->tiempos, k->ids,
                        NUM_CARACOLES, &k->traza);

    for (i = 0; i < NUM_CARACOLES; i++) {
        k->diferencia[i] = k->distancias[0] - k->distancias[i];
        if (i + 1 < NUM_CARACOLES) {
            if (k->distancias[i] != k->distancias[i + 1])  k->desempate[i] = DESEMPATE_NINGUNO;
            else if (k->tiempos[i] != k->tiempos[i + 1])   k->desempate[i] = DESEMPATE_POR_TIEMPO;
            else                                           k->desempate[i] = DESEMPATE_EMPATE_TOTAL;
        } else {
            k->desempate[i] = DESEMPATE_NINGUNO;
        }
    }
    k->cantidad_campeones = 1;
    while (k->cantidad_campeones < NUM_CARACOLES &&
           k->distancias[k->cantidad_campeones] == k->distancias[0] &&
           k->tiempos[k->cantidad_campeones]    == k->tiempos[0])
        k->cantidad_campeones++;
}

int ranking_is_sorted(const Ranking *k)
{
    int i;
    for (i = 0; i + 1 < NUM_CARACOLES; i++)
        if (ranking_a_va_despues(k->distancias[i], k->tiempos[i],
                                 k->distancias[i + 1], k->tiempos[i + 1]))
            return 0;
    return 1;
}
