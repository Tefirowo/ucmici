/* busqueda.h - busqueda lineal y binaria iterativa */
#ifndef BUSQUEDA_H
#define BUSQUEDA_H

#include "catalogo.h"

/* Busqueda binaria por id. REQUIERE arr ordenado por id ascendente.
 * Retorna el indice o -1 si no existe. comparaciones recibe el conteo. */
int busqueda_binaria_id(const Item *arr, int n, int id, long *comparaciones);

/* Busqueda lineal por categoria (no requiere orden).
 * Retorna el indice de la primera coincidencia o -1. */
int busqueda_lineal_categoria(const Item *arr, int n, const char *categoria, long *comparaciones);

#endif
