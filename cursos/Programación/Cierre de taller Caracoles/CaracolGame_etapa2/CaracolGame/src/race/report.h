/*
 * report.h - Salida TEXTUAL verificable (seccion 6 "Salida" del PDF y
 * seccion 16 del enunciado). La interfaz grafica no la reemplaza: sirve
 * para comprobar la logica leyendo la consola o un archivo.
 */
#ifndef RACE_REPORT_H
#define RACE_REPORT_H

#include <stdio.h>
#include <stddef.h>
#include "race/race.h"
#include "race/ranking.h"

/* 105 min -> "1 h 45 min" */
void report_format_time(int minutos, char *buf, size_t n);

void report_roll(FILE *f, const Race *r, const RollResult *t);
/* "--- Estado de la ronda N ---" con distancias acumuladas (formato del PDF) */
void report_round_state(FILE *f, const Race *r, int ronda);
void report_sort_trace(FILE *f, const Ranking *k);
/* POSICION | NOMBRE | DISTANCIA | TIEMPO (+ diferencia y desempate) */
void report_ranking(FILE *f, const Ranking *k);

#endif
