/* ordenamiento.h - algoritmos de ordenamiento ITERATIVOS (sin recursion) */
#ifndef ORDENAMIENTO_H
#define ORDENAMIENTO_H

#include "catalogo.h"

/* Ambos ordenan EN EL LUGAR (modifican arr) segun el comparador cmp y
 * retornan la cantidad de comparaciones realizadas.
 * Con n = 0 o n = 1 no hacen nada y retornan 0. */
long insertion_sort(Item *arr, int n, Comparador cmp);   /* O(n^2), O(1) extra, estable */
long selection_sort(Item *arr, int n, Comparador cmp);   /* O(n^2), O(1) extra, no estable */

/* Retorna 1 si arr esta ordenado segun cmp, 0 si no. */
int esta_ordenado(const Item *arr, int n, Comparador cmp);

#endif
