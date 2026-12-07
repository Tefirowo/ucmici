/*
 * placeholders.h - Imagenes de reemplazo generadas por codigo.
 *
 * Se usan SOLO cuando falta el PNG real. Son claramente identificables:
 *  - caracol: borde magenta a cuadros
 *  - duendes: marco cian alrededor del lienzo
 * Los duendes placeholder llevan el torso en el color clave (#ff00ff), asi
 * el recolor se puede probar sin tener arte todavia.
 */
#ifndef RENDERING_PLACEHOLDERS_H
#define RENDERING_PLACEHOLDERS_H

#include "raylib.h"

#define PH_GRADAS  0
#define PH_CARRERA 1

Image placeholder_snail_image(Color caparazon);
/* kind: PH_GRADAS (poses 0..4) o PH_CARRERA (poses 0..3). */
Image placeholder_gnome_image(int kind, int pose, int variante);

#endif
