/* catalogo.h
 * Define el tipo Item y las funciones para cargar, mostrar y liberar
 * el catalogo, ademas de los comparadores usados por los ordenamientos.
 */
#ifndef CATALOGO_H   /* Include guard: evita incluir este .h dos veces */
#define CATALOGO_H

#define NOMBRE_MAX    50   /* incluye el '\0' final */
#define CATEGORIA_MAX 30

/* Un registro del catalogo */
typedef struct {
    int  id;
    char nombre[NOMBRE_MAX];
    char categoria[CATEGORIA_MAX];
    int  stock;
    int  precio;
} Item;

/* Tipo "puntero a funcion comparadora".
 * Retorna <0 si a va antes que b, 0 si son iguales, >0 si a va despues. */
typedef int (*Comparador)(const Item *a, const Item *b);

/* Lee el archivo y crea el arreglo dinamico.
 * - ruta:     archivo de entrada
 * - cantidad: parametro de salida, recibe cuantos registros se cargaron
 * Retorna el arreglo (malloc) o NULL si hubo error. Quien lo llama debe
 * liberarlo con liberar_catalogo(). */
Item *cargar_catalogo(const char *ruta, int *cantidad);

/* Libera el arreglo dinamico (acepta NULL sin problema). */
void liberar_catalogo(Item *arr);

/* Impresion */
void imprimir_item(const Item *it);
void imprimir_catalogo(const Item *arr, int n);

/* Comparadores (ascendentes) */
int cmp_id(const Item *a, const Item *b);
int cmp_precio(const Item *a, const Item *b);
int cmp_stock(const Item *a, const Item *b);

#endif
