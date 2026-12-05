/*
 * snail.h - Datos FIJOS de los cinco participantes (tabla de la seccion 2
 * del PDF). Unica fuente de verdad de nombres: race.c los copia de aqui.
 * Personalidad y color son solo visuales; nunca influyen en las tiradas.
 */
#ifndef RACE_SNAIL_H
#define RACE_SNAIL_H

#include "config.h"

typedef struct {
    const char   *nombre;           /* UTF-8, con tildes como en el PDF */
    const char   *personalidad;
    const char   *color_caparazon;
    unsigned char rgb[3];
    const char   *carpeta_assets;   /* sin tildes: assets/snails/<carpeta>/ */
} SnailInfo;

/* id en [0, NUM_CARACOLES). Devuelve NULL si esta fuera de rango. */
const SnailInfo *snail_info(int id);

#endif
