/*
 * cli_demo.c - Carrera completa por consola (sin graficos).
 * Uso: ./cli_demo [semilla]
 * Sirve para verificar el motor: misma semilla => misma salida.
 */
#include <stdio.h>
#include "config.h"
#include "core/random.h"
#include "race/race.h"
#include "race/ranking.h"
#include "race/report.h"

int main(int argc, char **argv)
{
    Race race;
    Ranking rk;
    RollResult t;
    uint64_t seed;
    char sbuf[32];
    int ronda;

    if (argc > 1) {
        SeedParseResult pr = seed_parse(argv[1], &seed);
        if (pr != SEED_OK) {
            fprintf(stderr, "Semilla invalida: %s\n", seed_parse_mensaje(pr));
            return 1;
        }
    } else {
        seed = seed_from_clock();      /* UNA sola vez por partida */
    }

    race_init(&race, seed);
    seed_format(seed, sbuf, sizeof sbuf);
    printf("=== La Gran Carrera de Caracoles (modo texto) ===\nSemilla: %s\n\n", sbuf);

    for (ronda = 1; ronda <= NUM_RONDAS; ronda++) {
        printf("RONDA %d / %d\n", ronda, NUM_RONDAS);
        while (!race_finished(&race) && race.ronda_actual == ronda - 1) {
            if (race_roll_next(&race, &t) != RACE_OK) break;
            report_roll(stdout, &race, &t);
        }
        report_round_state(stdout, &race, ronda);
        printf("\n");
    }

    printf("=== Ordenando el ranking... ===\n");
    ranking_from_race(&race, &rk);
    report_sort_trace(stdout, &rk);
    printf("\n");
    report_ranking(stdout, &rk);
    printf("\nSemilla utilizada: %s\n", sbuf);
    return 0;
}
