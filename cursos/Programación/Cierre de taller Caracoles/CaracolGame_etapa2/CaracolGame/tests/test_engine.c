/* Pruebas del motor (Etapa 2). Cubre requisitos 22.1-22.8 y 22.14 en lo
 * que no depende de graficos; apuestas/persistencia llegan en la Etapa 8. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "config.h"
#include "core/random.h"
#include "race/race.h"
#include "race/ranking.h"
#include "race/snail.h"

static int g_checks = 0, g_fail = 0;
#define CHECK(cond, msg) do { g_checks++; if (!(cond)) { g_fail++; \
    printf("  FALLA [%s:%d] %s\n", __FILE__, __LINE__, msg); } } while (0)

typedef char assert_5_caracoles[(NUM_CARACOLES == 5) ? 1 : -1];
typedef char assert_5_rondas[(NUM_RONDAS == 5) ? 1 : -1];
typedef char assert_rango[(AVANCE_MIN_CM == 1 && AVANCE_MAX_CM == 10) ? 1 : -1];

static void run_full(Race *r)
{
    RollResult t;
    while (race_roll_next(r, &t) == RACE_OK) { }
}

static void test_participantes(void)
{
    Race r; int i;
    const char *esperado[5] = { "Turbo", "Rayo", "Chispa", "Bomb\xC3\xB3n", "Rel\xC3\xA1mpago" };
    printf("[1] cinco participantes fijos\n");
    race_init(&r, 1);
    for (i = 0; i < 5; i++) CHECK(strcmp(r.nombres[i], esperado[i]) == 0, "nombre fijo");
    CHECK(snail_info(5) == NULL && snail_info(-1) == NULL, "no hay sexto caracol");
}

static void test_rondas_y_rango(void)
{
    Race r; RollResult t; uint64_t s; int i, rr, v, tot = 0;
    long hist[AVANCE_MAX_CM + 1];
    printf("[2,3] cinco rondas, tiradas en 1..10, tiempos en rango\n");
    memset(hist, 0, sizeof hist);
    for (s = 1; s <= 20000; s++) {
        race_init(&r, s);
        for (i = 0; i < NUM_RONDAS * NUM_CARACOLES; i++) {
            CHECK(race_roll_next(&r, &t) == RACE_OK, "tirada valida");
            if (t.avance < 1 || t.avance > 10 || t.tiempo_ronda < TIEMPO_RONDA_MIN ||
                t.tiempo_ronda > TIEMPO_RONDA_MAX) CHECK(0, "fuera de rango");
            hist[t.avance]++; tot++;
        }
        CHECK(race_finished(&r) && r.ronda_actual == NUM_RONDAS, "exactamente 5 rondas");
        CHECK(race_roll_next(&r, &t) == RACE_ERR_TERMINADA, "no hay 6a ronda");
    }
    for (v = 1; v <= 10; v++) {
        double frac = (double)hist[v] / tot;
        CHECK(frac > 0.097 && frac < 0.103, "distribucion ~uniforme (+-3%)");
    }
    rr = 0; (void)rr;
}

static void test_acumulacion(void)
{
    Race r; uint64_t s; int c, k;
    printf("[4] acumulacion de distancias y tiempos\n");
    for (s = 100; s < 3100; s++) {
        race_init(&r, s); run_full(&r);
        for (c = 0; c < NUM_CARACOLES; c++) {
            int sd = 0, st = 0;
            for (k = 0; k < NUM_RONDAS; k++) { sd += r.avances[k][c]; st += r.tiempos_ronda[k][c]; }
            CHECK(sd == r.distancias[c], "distancia = suma de avances");
            CHECK(st == r.tiempos[c], "tiempo = suma de tiempos de ronda");
            CHECK(r.distancias[c] >= 5 && r.distancias[c] <= 50, "5 <= distancia <= 50");
            CHECK(race_distance_after_round(&r, NUM_RONDAS, c) == r.distancias[c], "estado ronda 5");
        }
    }
}

static void fill(Ranking *k, const int *d, const int *t)
{
    int i;
    memset(k, 0, sizeof *k);
    for (i = 0; i < 5; i++) {
        strcpy(k->nombres[i], snail_info(i)->nombre);
        k->distancias[i] = d[i]; k->tiempos[i] = t[i]; k->ids[i] = i;
    }
}
static void sort_fill(Ranking *k)
{
    ranking_bubble_sort(k->nombres, k->distancias, k->tiempos, k->ids, 5, &k->traza);
}

static void test_bubble(void)
{
    Rng g; int it, i, j, vistos[5], d0[5], t0[5]; Ranking k;
    printf("[5,6] Bubble Sort: correspondencia, orden y estabilidad\n");
    rng_seed(&g, 77);
    for (it = 0; it < 50000; it++) {
        for (i = 0; i < 5; i++) { d0[i] = rng_range(&g, 5, 9); t0[i] = rng_range(&g, 100, 102); }
        fill(&k, d0, t0); sort_fill(&k);
        memset(vistos, 0, sizeof vistos);
        for (i = 0; i < 5; i++) {
            int id = k.ids[i];
            CHECK(id >= 0 && id < 5, "id valido");
            vistos[id]++;
            CHECK(strcmp(k.nombres[i], snail_info(id)->nombre) == 0, "nombre sigue a su id");
            CHECK(k.distancias[i] == d0[id] && k.tiempos[i] == t0[id], "dist/tiempo siguen a su id");
        }
        for (i = 0; i < 5; i++) CHECK(vistos[i] == 1, "es una permutacion");
        for (i = 0; i < 4; i++) {
            CHECK(!ranking_a_va_despues(k.distancias[i], k.tiempos[i], k.distancias[i+1], k.tiempos[i+1]), "ordenado");
            if (k.distancias[i] == k.distancias[i+1] && k.tiempos[i] == k.tiempos[i+1])
                CHECK(k.ids[i] < k.ids[i+1], "estable en empate total");
        }
        for (i = 0; i < 5; i++) for (j = i + 1; j < 5; j++) (void)0;
    }
}

static void test_desempates(void)
{
    Ranking k;
    const int d1[5] = { 20, 20, 10, 30, 20 }, t1[5] = { 110, 100, 130, 120, 100 };
    const int d2[5] = { 10, 20, 30, 40, 50 }, t2[5] = { 100, 100, 100, 100, 100 };
    const int d3[5] = { 25, 25, 25, 25, 25 }, t3[5] = { 120, 110, 100, 130, 105 };
    const int d4[5] = { 31, 31, 31, 31, 31 }, t4[5] = { 100, 100, 100, 100, 100 };
    const int d5[5] = { 25, 21, 25, 12, 20 }, t5[5] = { 120, 150, 130, 100, 140 };
    printf("[7] desempates por tiempo\n");

    fill(&k, d1, t1); sort_fill(&k);
    CHECK(k.ids[0]==3 && k.ids[1]==1 && k.ids[2]==4 && k.ids[3]==0 && k.ids[4]==2, "orden mixto");

    fill(&k, d2, t2); sort_fill(&k);
    CHECK(k.ids[0]==4 && k.ids[1]==3 && k.ids[2]==2 && k.ids[3]==1 && k.ids[4]==0, "todas distintas");

    fill(&k, d3, t3); sort_fill(&k);   /* 5 empatados en distancia: manda el tiempo */
    CHECK(k.ids[0]==2 && k.ids[1]==4 && k.ids[2]==1 && k.ids[3]==0 && k.ids[4]==3, "5 empatados -> tiempo");

    fill(&k, d4, t4); sort_fill(&k);   /* empate total: orden original */
    CHECK(k.ids[0]==0 && k.ids[1]==1 && k.ids[2]==2 && k.ids[3]==3 && k.ids[4]==4, "empate total estable");

    fill(&k, d5, t5); sort_fill(&k);   /* dos con 25: id0 (120) antes que id2 (130) */
    CHECK(k.ids[0]==0 && k.ids[1]==2 && k.ids[2]==1 && k.ids[3]==4 && k.ids[4]==3, "misma dist., distinto tiempo");
}

static void test_ranking_desde_carrera(void)
{
    Race r; Ranking k; uint64_t s; int i, antes[5];
    printf("[ranking] derivados y carrera intacta\n");
    for (s = 1; s <= 5000; s++) {
        race_init(&r, s); run_full(&r);
        memcpy(antes, r.distancias, sizeof antes);
        ranking_from_race(&r, &k);
        CHECK(memcmp(antes, r.distancias, sizeof antes) == 0, "los carriles no se reordenan");
        CHECK(ranking_is_sorted(&k), "ranking ordenado");
        CHECK(k.diferencia[0] == 0, "dif. del 1o = 0");
        for (i = 0; i < 5; i++) CHECK(k.diferencia[i] == k.distancias[0] - k.distancias[i], "diferencia");
        CHECK(k.cantidad_campeones >= 1 && k.cantidad_campeones <= 5, "campeones");
    }
    /* caso forzado de empate total en 1o */
    race_init(&r, 1);
    for (i = 0; i < 5; i++) { r.distancias[i] = 40; r.tiempos[i] = 120; }
    ranking_from_race(&r, &k);
    CHECK(k.cantidad_campeones == 5 && k.desempate[0] == DESEMPATE_EMPATE_TOTAL, "campeones compartidos");
}

static void test_semillas(void)
{
    Race a, b; Rng ref; uint64_t v; int i, c, k, difiere = 0; RollResult t;
    uint64_t sc;
    printf("[8] semillas: reproducibilidad, validacion, independencia de flujos\n");

    race_init(&a, 20261201123456ULL); run_full(&a);
    race_init(&b, 20261201123456ULL); run_full(&b);
    CHECK(memcmp(a.avances, b.avances, sizeof a.avances) == 0, "misma semilla -> mismos avances");
    CHECK(memcmp(a.tiempos_ronda, b.tiempos_ronda, sizeof a.tiempos_ronda) == 0, "misma semilla -> mismos tiempos");

    race_init(&b, 20261201123457ULL); run_full(&b);
    CHECK(memcmp(a.avances, b.avances, sizeof a.avances) != 0, "semilla distinta -> carrera distinta");

    /* Los avances salen SOLO del flujo 1, en orden ronda -> carril. */
    rng_seed(&ref, 987654321ULL);
    race_init(&a, 987654321ULL); run_full(&a);
    for (k = 0; k < NUM_RONDAS; k++)
        for (c = 0; c < NUM_CARACOLES; c++)
            if (a.avances[k][c] != rng_range(&ref, 1, 10)) difiere = 1;
    CHECK(!difiere, "avances independientes de la politica de tiempos");

    CHECK(seed_parse("12345", &v) == SEED_OK && v == 12345, "semilla simple");
    CHECK(seed_parse("  42  ", &v) == SEED_OK && v == 42, "espacios extremos");
    CHECK(seed_parse("18446744073709551615", &v) == SEED_OK && v == UINT64_MAX, "maximo uint64");
    CHECK(seed_parse("18446744073709551616", &v) == SEED_DEMASIADO_GRANDE, "overflow");
    CHECK(seed_parse("123456789012345678901234", &v) == SEED_DEMASIADO_GRANDE, "muy larga");
    CHECK(seed_parse("", &v) == SEED_VACIA && seed_parse("   ", &v) == SEED_VACIA, "vacia");
    CHECK(seed_parse(NULL, &v) == SEED_VACIA, "NULL");
    CHECK(seed_parse("abc", &v) == SEED_NO_NUMERICA, "letras");
    CHECK(seed_parse("-5", &v) == SEED_NO_NUMERICA, "negativa");
    CHECK(seed_parse("12 34", &v) == SEED_NO_NUMERICA, "espacio interno");
    CHECK(seed_parse("1e5", &v) == SEED_NO_NUMERICA, "notacion cientifica");

    sc = seed_from_clock();
    CHECK(sc > 20200101000000ULL * 1000u && sc < 21000101000000ULL * 1000u, "semilla de reloj plausible");

    for (i = 0; i < 3; i++) (void)t;
}

static void test_guardas(void)
{
    Race r; RollResult t; Race copia;
    printf("[14] guardas anti-tirada duplicada (pausa/animaciones no generan tiradas)\n");
    race_init(&r, 5);
    CHECK(race_roll(&r, 2, &t) == RACE_ERR_ORDEN, "saltar un caracol");
    CHECK(race_roll(&r, 9, &t) == RACE_ERR_ARG && race_roll(&r, -1, &t) == RACE_ERR_ARG, "carril invalido");
    CHECK(race_roll(&r, 0, &t) == RACE_OK, "tira el 0");
    copia = r;
    CHECK(race_roll(&r, 0, &t) == RACE_ERR_ORDEN, "repetir tirada del 0");
    CHECK(memcmp(&copia, &r, sizeof r) == 0, "un rechazo NO consume numeros aleatorios ni cambia estado");
    CHECK(race_roll(NULL, 0, &t) == RACE_ERR_ARG, "puntero nulo");
    CHECK(race_roll_next(&r, NULL) == RACE_OK, "out puede ser NULL");
    CHECK(race_leader(&r) >= 0 && race_leader(&r) < 5, "lider valido");
}

int main(void)
{
    test_participantes();
    test_rondas_y_rango();
    test_acumulacion();
    test_bubble();
    test_desempates();
    test_ranking_desde_carrera();
    test_semillas();
    test_guardas();
    printf("\n%d comprobaciones, %d fallas\n", g_checks, g_fail);
    return g_fail ? 1 : 0;
}
