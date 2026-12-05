/* main.c - orquesta el flujo del enunciado */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "catalogo.h"
#include "ordenamiento.h"
#include "busqueda.h"

int main(int argc, char *argv[])
{
    const char *ruta = (argc > 1) ? argv[1] : "catalogo.txt";
    int n = 0, idx;
    long comp;
    Item *catalogo, *copia;

    /* 1. Carga */
    catalogo = cargar_catalogo(ruta, &n);
    if (catalogo == NULL) return EXIT_FAILURE;
    printf("[OK] %d registros cargados en memoria dinamica.\n", n);

    /* 2. Ordenar por id con Insertion Sort */
    comp = insertion_sort(catalogo, n, cmp_id);
    printf("--- Catalogo ordenado por ID (Insertion Sort iterativo) ---\n");
    imprimir_catalogo(catalogo, n);
    printf("(comparaciones del ordenamiento: %ld)\n", comp);

    /* 3. Busqueda binaria: solo valida si el arreglo esta ordenado por id */
    printf("--- Busqueda Binaria Iterativa (ID = 107) ---\n");
    if (!esta_ordenado(catalogo, n, cmp_id)) {
        printf("Error: el arreglo no esta ordenado por ID.\n");
    } else {
        idx = busqueda_binaria_id(catalogo, n, 107, &comp);
        if (idx >= 0)
            printf("Resultado: Encontrado en indice %d (comparaciones: %ld) -> %s ($%d, Stock: %d)\n",
                   idx, comp, catalogo[idx].nombre, catalogo[idx].precio, catalogo[idx].stock);
        else
            printf("Resultado: No encontrado (comparaciones: %ld)\n", comp);
    }

    /* 4. Busqueda lineal por categoria */
    printf("--- Busqueda Lineal (Categoria = \"Medicion\") ---\n");
    idx = busqueda_lineal_categoria(catalogo, n, "Medicion", &comp);
    if (idx >= 0)
        printf("Resultado: Encontrado en indice %d (comparaciones: %ld) -> %s ($%d, Stock: %d)\n",
               idx, comp, catalogo[idx].nombre, catalogo[idx].precio, catalogo[idx].stock);
    else
        printf("Resultado: No encontrado (comparaciones: %ld)\n", comp);

    /* 5. EXTRA (opcional): segundo algoritmo, Selection Sort por precio,
     *    sobre una COPIA para no desordenar el catalogo por id. */
    copia = (Item *)malloc((size_t)n * sizeof(Item));
    if (copia != NULL) {
        memcpy(copia, catalogo, (size_t)n * sizeof(Item));
        comp = selection_sort(copia, n, cmp_precio);
        printf("--- Extra: ordenado por precio (Selection Sort iterativo, %ld comparaciones) ---\n", comp);
        imprimir_catalogo(copia, n);
        free(copia);
    }

    /* 6. Liberar memoria */
    liberar_catalogo(catalogo);
    printf("[OK] Memoria liberada correctamente. Fin del programa.\n");
    return EXIT_SUCCESS;
}
