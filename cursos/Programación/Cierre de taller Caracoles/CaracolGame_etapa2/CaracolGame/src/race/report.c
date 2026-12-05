#include "race/report.h"

/* Imprime un nombre UTF-8 rellenando por CARACTERES (no por bytes),
 * para que "Bombón" y "Relámpago" queden alineados en las columnas. */
static void put_name(FILE *f, const char *s, int ancho)
{
    int chars = 0;
    const char *p;
    for (p = s; *p; p++) if (((unsigned char)*p & 0xC0) != 0x80) chars++;
    fputs(s, f);
    while (chars++ < ancho) fputc(' ', f);
}

void report_format_time(int minutos, char *buf, size_t n)
{
    snprintf(buf, n, "%d h %02d min", minutos / 60, minutos % 60);
}

void report_roll(FILE *f, const Race *r, const RollResult *t)
{
    char tm[32];
    report_format_time(t->tiempo_acumulado, tm, sizeof tm);
    fputs("  ", f); put_name(f, r->nombres[t->caracol], 10);
    fprintf(f, " tirada: %2d cm | %d + %d = %d cm | tiempo ronda: %d min (acum. %s)\n",
            t->avance, t->distancia_previa, t->avance,
            t->distancia_nueva, t->tiempo_ronda, tm);
}

void report_round_state(FILE *f, const Race *r, int ronda)
{
    int i;
    fprintf(f, "--- Estado de la ronda %d ---\n", ronda);
    for (i = 0; i < NUM_CARACOLES; i++)
    {   put_name(f, r->nombres[i], 10);
        fprintf(f, ": %d cm\n", race_distance_after_round(r, ronda, i)); }
}

void report_sort_trace(FILE *f, const Ranking *k)
{
    int i, n = k->traza.intercambios < SORT_MAX_SWAPS ? k->traza.intercambios : SORT_MAX_SWAPS;
    fprintf(f, "Bubble Sort: %d pasada(s), %d intercambio(s)\n", k->traza.pasadas, k->traza.intercambios);
    for (i = 0; i < n; i++)
        fprintf(f, "  intercambio %d: posiciones %d <-> %d\n", i + 1,
                k->traza.pos_a[i] + 1, k->traza.pos_a[i] + 2);
}

void report_ranking(FILE *f, const Ranking *k)
{
    int i;
    char tm[32];
    fprintf(f, "POSICION | NOMBRE     | DISTANCIA | TIEMPO       | DIF. 1o\n");
    fprintf(f, "---------+------------+-----------+--------------+--------\n");
    for (i = 0; i < NUM_CARACOLES; i++) {
        report_format_time(k->tiempos[i], tm, sizeof tm);
        fprintf(f, "%8d | ", i + 1);
        put_name(f, k->nombres[i], 10);
        fprintf(f, " | %6d cm | %-12s | -%d cm", k->distancias[i], tm, k->diferencia[i]);
        if (i == 0 && k->cantidad_campeones == 1) fprintf(f, "  (ganador)");
        if (i + 1 < NUM_CARACOLES) {
            if (k->desempate[i] == DESEMPATE_POR_TIEMPO)
                fprintf(f, "  [supera a %s por menor tiempo]", k->nombres[i + 1]);
            else if (k->desempate[i] == DESEMPATE_EMPATE_TOTAL)
                fprintf(f, "  [empate total con %s: distancia y tiempo iguales]", k->nombres[i + 1]);
        }
        fprintf(f, "\n");
    }
    if (k->cantidad_campeones > 1)
        fprintf(f, "Empate total en el primer lugar entre %d caracoles: campeones compartidos.\n",
                k->cantidad_campeones);
}
