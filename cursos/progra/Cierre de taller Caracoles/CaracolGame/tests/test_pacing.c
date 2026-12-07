#include <stdio.h>
#include "core/pacing.h"

int main(void)
{
    Pacing p = pacing_default();
    float t = pacing_total_seconds(&p);
    int fail = 0;
    printf("Duracion total a velocidad 1.0: %.1f s\n", t);
    if (t < 55.0f || t > 65.0f) { printf("FALLA: fuera de 55..65 s\n"); fail = 1; }
    p.speed = 2.0f;
    if (pacing_total_seconds(&p) > t * 0.51f) { printf("FALLA: speed 2.0 no divide a la mitad\n"); fail = 1; }
    p.speed = 0.0f;   /* no debe dividir por cero */
    if (pacing_total_seconds(&p) <= 0.0f) { printf("FALLA: speed 0\n"); fail = 1; }
    printf(fail ? "pacing: FALLO\n" : "pacing: OK\n");
    return fail;
}
