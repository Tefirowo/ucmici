/*
 * pacing.h - Duraciones (en segundos) de cada fase de una partida.
 *
 * OBJETIVO: una partida completa (intro -> 5 rondas -> ordenamiento ->
 * podio -> resultados) dura ~60 s con speed = 1.0.
 *
 * Esto es SOLO presentacion: ningun valor de aqui afecta a race.c.
 * Para acelerar o frenar todo, cambia `speed` (menu de configuracion).
 * Para reajustar el ritmo, edita pacing_default() y comprueba que
 * pacing_total_seconds() siga cerca de 60 (lo verifica tests/test_pacing.c).
 */
#ifndef CORE_PACING_H
#define CORE_PACING_H

typedef struct {
    float intro;             /* presentacion de caracoles y duendes        */
    float roll_windup;       /* duende prepara la tirada (animacion)       */
    float roll_reveal;       /* se muestra numero + operacion              */
    float round_summary;     /* tabla "Estado de la ronda N"               */
    float sort_calc;         /* animacion de Bubble Sort                   */
    float podium;            /* transicion + entrada al podio              */
    float final_results;     /* pantalla de resultados antes de seguir     */
    float speed;             /* multiplicador global (1.0 = normal)        */
} Pacing;

Pacing pacing_default(void);
/* Duracion real en segundos (ya dividida por speed). */
float  pacing_roll_seconds(const Pacing *p);     /* windup + reveal      */
float  pacing_total_seconds(const Pacing *p);    /* partida completa     */

#endif
