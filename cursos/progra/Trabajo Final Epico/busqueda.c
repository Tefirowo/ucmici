/* busqueda.c */
#include <string.h>
#include "busqueda.h"

int busqueda_binaria_id(const Item *arr, int n, int id, long *comparaciones)
{
    int low = 0, high = n;   /* intervalo semiabierto [low, high) */
    int mid;

    *comparaciones = 0;
    if (arr == NULL) return -1;

    while (low < high) {
        /* low + (high - low) / 2 evita el desbordamiento de (low + high) / 2 */
        mid = low + (high - low) / 2;
        (*comparaciones)++;

        if (arr[mid].id == id)      return mid;        /* encontrado */
        else if (arr[mid].id < id)  low = mid + 1;     /* descarta mitad izquierda */
        else                        high = mid;        /* descarta mitad derecha */
    }
    return -1;   /* no encontrado */
}

int busqueda_lineal_categoria(const Item *arr, int n, const char *categoria, long *comparaciones)
{
    int i;

    *comparaciones = 0;
    if (arr == NULL || categoria == NULL) return -1;

    for (i = 0; i < n; i++) {
        (*comparaciones)++;
        if (strcmp(arr[i].categoria, categoria) == 0) return i;
    }
    return -1;
}
