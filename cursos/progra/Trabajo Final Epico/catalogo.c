/* catalogo.c - implementacion de catalogo.h */
#include <stdio.h>
#include <stdlib.h>
#include "catalogo.h"
#include "colores.h"

#define LINEA_MAX 256

Item *cargar_catalogo(const char *ruta, int *cantidad)
{
    FILE *f;
    Item *arr;
    char linea[LINEA_MAX];
    int n, i;

    if (ruta == NULL || cantidad == NULL) return NULL;
    *cantidad = 0;

    f = fopen(ruta, "r");
    if (f == NULL) {
        fprintf(stderr, C_ROJO C_NEGRITA "[ERROR]" C_RESET C_ROJO " No se pudo abrir '%s'." C_RESET "\n", ruta);
        return NULL;
    }

    /* Primera linea: cantidad de registros */
    if (fgets(linea, sizeof(linea), f) == NULL || sscanf(linea, "%d", &n) != 1 || n <= 0) {
        fprintf(stderr, C_ROJO C_NEGRITA "[ERROR]" C_RESET C_ROJO " Primera linea invalida (se esperaba un entero > 0)." C_RESET "\n");
        fclose(f);
        return NULL;
    }

    /* Memoria dinamica: n items contiguos. Siempre validar el malloc. */
    arr = (Item *)malloc((size_t)n * sizeof(Item));
    if (arr == NULL) {
        fprintf(stderr, C_ROJO C_NEGRITA "[ERROR]" C_RESET C_ROJO " Sin memoria." C_RESET "\n");
        fclose(f);
        return NULL;
    }

    for (i = 0; i < n; i++) {
        /* %49[^;] = lee hasta 49 chars que no sean ';' (deja 1 para el '\0',
         * evita desbordar el buffer). Si cambias NOMBRE_MAX/CATEGORIA_MAX,
         * cambia estos numeros (MAX-1). */
        if (fgets(linea, sizeof(linea), f) == NULL ||
            sscanf(linea, "%d;%49[^;];%29[^;];%d;%d",
                   &arr[i].id, arr[i].nombre, arr[i].categoria,
                   &arr[i].stock, &arr[i].precio) != 5) {
            fprintf(stderr, C_ROJO C_NEGRITA "[ERROR]" C_RESET C_ROJO " Registro invalido en el item %d." C_RESET "\n", i + 1);
            free(arr);          /* no dejar fugas si falla a medio camino */
            fclose(f);
            return NULL;
        }
    }

    fclose(f);
    *cantidad = n;
    return arr;
}

void liberar_catalogo(Item *arr)
{
    free(arr);   /* free(NULL) es valido y no hace nada */
}

void imprimir_item(const Item *it)
{
    printf("ID: " C_AMARILLO "%d" C_RESET " | Nombre: " C_MAGENTA "%s" C_RESET
           " | Cat: " C_CYAN "%s" C_RESET " | Stock: " C_AZUL "%d" C_RESET
           " | Precio: " C_VERDE "$%d" C_RESET "\n",
           it->id, it->nombre, it->categoria, it->stock, it->precio);
}

void imprimir_catalogo(const Item *arr, int n)
{
    int i;
    for (i = 0; i < n; i++) imprimir_item(&arr[i]);
}

/* (a > b) - (a < b) da -1, 0 o 1 sin riesgo de desbordamiento
 * (a - b podria desbordar con enteros muy grandes). */
int cmp_id(const Item *a, const Item *b)     { return (a->id > b->id)         - (a->id < b->id); }
int cmp_precio(const Item *a, const Item *b) { return (a->precio > b->precio) - (a->precio < b->precio); }
int cmp_stock(const Item *a, const Item *b)  { return (a->stock > b->stock)   - (a->stock < b->stock); }