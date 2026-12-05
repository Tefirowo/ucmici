/* ordenamiento.c */
#include <stddef.h>
#include "ordenamiento.h"

long insertion_sort(Item *arr, int n, Comparador cmp)
{
    long comparaciones = 0;
    int i, j;
    Item clave;

    if (arr == NULL || cmp == NULL) return 0;

    /* arr[0..i-1] ya esta ordenado; insertamos arr[i] en su lugar */
    for (i = 1; i < n; i++) {
        clave = arr[i];          /* copia del elemento a insertar */
        j = i - 1;

        while (j >= 0) {
            comparaciones++;
            if (cmp(&arr[j], &clave) > 0) {
                arr[j + 1] = arr[j];   /* desplaza a la derecha */
                j--;
            } else {
                break;                 /* ya encontro su posicion */
            }
        }
        arr[j + 1] = clave;      /* inserta en el hueco */
    }
    return comparaciones;
}

long selection_sort(Item *arr, int n, Comparador cmp)
{
    long comparaciones = 0;
    int i, j, min;
    Item tmp;

    if (arr == NULL || cmp == NULL) return 0;

    for (i = 0; i < n - 1; i++) {
        min = i;                          /* indice del menor del tramo restante */
        for (j = i + 1; j < n; j++) {
            comparaciones++;
            if (cmp(&arr[j], &arr[min]) < 0) min = j;
        }
        if (min != i) {                   /* intercambio (swap) */
            tmp = arr[i];
            arr[i] = arr[min];
            arr[min] = tmp;
        }
    }
    return comparaciones;
}

int esta_ordenado(const Item *arr, int n, Comparador cmp)
{
    int i;
    if (arr == NULL || cmp == NULL) return 0;
    for (i = 1; i < n; i++) {
        if (cmp(&arr[i - 1], &arr[i]) > 0) return 0;
    }
    return 1;
}
