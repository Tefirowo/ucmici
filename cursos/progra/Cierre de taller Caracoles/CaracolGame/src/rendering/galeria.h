/*
 * galeria.h - SALA DE PRUEBAS: un espacio grande para ver TODOS los sprites.
 *
 * Tecla G (en main) entra/sale. Es una sala 3D con suelo cuadriculado (1 cuadro
 * = 1 unidad de mundo) y cuatro zonas, de izquierda a derecha:
 *   1 CARACOLES     5 filas (uno por nombre) x 12 columnas (3 estados x 4 vistas),
 *                   mas una fila "AUTO" que elige la vista segun la camara.
 *   2 DUENDES CARRERA  5 filas (color de cada caracol) x 4 poses.
 *   3 DUENDES GRADAS   variantes x 5 poses + tira con todos los colores de torso.
 *   4 ESCALA        regla en unidades, carril de 1.3 y alturas de referencia.
 * Cada celda indica si usa arte propio, un respaldo o un placeholder.
 *
 * Controles: WASD mover | Q/E bajar/subir | clic derecho + mover = mirar |
 *   rueda = acercar | SHIFT = rapido | 1-4 ir a la zona | F cambiar fondo |
 *   ESPACIO pausa animacion | [ ] cuadro anterior/siguiente (en pausa) | G salir
 */
#ifndef RENDERING_GALERIA_H
#define RENDERING_GALERIA_H

#include "raylib.h"
#include "rendering/renderer.h"

typedef struct {
    Vector3 pos;
    float   yaw, pitch;     /* yaw 0 mira hacia -Z */
    int     fondo;
    int     pausa;
    int     cuadro_manual;
    float   t;
    const char *captura;    /* ruta PNG: guarda una imagen tras 60 cuadros (pruebas) */
    int     frames, terminado;
} Galeria;

void galeria_init(Galeria *g);
void galeria_ir_a(Galeria *g, int zona);                 /* 1..4 */
void galeria_update(Galeria *g, Renderer *r, float dt);
void galeria_draw(Galeria *g, Renderer *r);              /* hace su propio BeginDrawing/EndDrawing */

#endif
