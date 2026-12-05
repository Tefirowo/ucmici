#include <stdio.h>

void insertionSort(int arr[], int n) {
    for (int i = 1; i < n; i++) {
        int clave = arr[i];
        int j = i - 1;

        // Desplaza hacia la derecha los elementos mayores que 'clave'
        while (j >= 0 && arr[j] > clave) {
            arr[j + 1] = arr[j];
            j--;
        }

        // Inserta 'clave' en su posición correcta
        arr[j + 1] = clave;
    }
}

void imprimirArreglo(int arr[], int n) {
    for (int i = 0; i < n; i++) {
        printf("%d ", arr[i]);
    }
    printf("\n");
}

int main() {
    int numeros[] = {12, 11, 13, 5, 6};
    int n = sizeof(numeros) / sizeof(numeros[0]);

    printf("Arreglo original: ");
    imprimirArreglo(numeros, n);

    insertionSort(numeros, n);

    printf("Arreglo ordenado: ");
    imprimirArreglo(numeros, n);

    return 0;
}