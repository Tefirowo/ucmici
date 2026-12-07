/*
 * config.h - Constantes ACADEMICAS de "La Gran Carrera de Caracoles".
 *
 * Fuente: El_Juego.pdf (Taller de Ordenamiento, UCM-Talca 2026).
 * ESTAS CONSTANTES NO SON CONFIGURABLES POR EL USUARIO, ni en el modo
 * normal ni en el personalizado.
 *
 * NOTA SOBRE LA PISTA (leer antes de tocar nada visual):
 *   El PDF dice que la Gran Hoja de Roble mide 100 cm, pero con 5 rondas de
 *   1..10 cm el maximo posible es 5*10 = 50 cm. Ningun caracol llega a la
 *   meta fisica y la carrera termina igual al cerrar la ronda 5.
 *   PISTA_*_CM es SOLO escala visual: nunca debe usarse para recortar,
 *   escalar o modificar distancias calculadas. El ranking depende
 *   exclusivamente de race.c + ranking.c.
 */
#ifndef CONFIG_H
#define CONFIG_H

/* ---- Reglas del PDF (Reglas 1-3) ---- */
#define NUM_CARACOLES   5
#define NUM_RONDAS      5
#define AVANCE_MIN_CM   1
#define AVANCE_MAX_CM   10

#define NOMBRE_LEN      20      /* "char nombres[][20]" como en el PDF */

/* ---- Politica de cronometraje (ver docs/PLAN_TECNICO.md, seccion 3) ---- */
#define TIEMPO_RONDA_MIN 20     /* minutos simulados por ronda, minimo */
#define TIEMPO_RONDA_MAX 30     /* minutos simulados por ronda, maximo */

/* ---- Solo presentacion visual ---- */
#define PISTA_NORMAL_CM      100
#define PISTA_CUSTOM_MIN_CM  50
#define PISTA_CUSTOM_MAX_CM  300

#endif
