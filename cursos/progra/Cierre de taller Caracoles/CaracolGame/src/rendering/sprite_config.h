/*
 * sprite_config.h - Tamanos de sprites EN EL MUNDO y reglas de arte.
 *
 * El arte puede tener cualquier resolucion hasta 512x512. El tamano en
 * pantalla NO depende de los pixeles del PNG: se fija aqui por el ALTO en
 * unidades de mundo; el ancho sale de la proporcion del PNG.
 * (1 carril mide 1.3 unidades de ancho.)
 *
 * IMPORTANTE para tus dibujos: todos los PNG de un mismo personaje deben
 * tener el MISMO lienzo (mismo ancho y alto) y los pies en el borde
 * inferior, centrados. Asi no "saltan" al cambiar de fotograma.
 */
#ifndef RENDERING_SPRITE_CONFIG_H
#define RENDERING_SPRITE_CONFIG_H

#define SPRITE_MAX_LADO_PX     512     /* tope del arte (solo avisa si lo superas) */

#define SPRITE_ALTO_CARACOL    0.95f   /* alto del lienzo del caracol, en mundo   */
#define SPRITE_ALTO_DUENDE     1.05f   /* duendes de carrera                       */
#define SPRITE_ALTO_GRADAS     0.80f   /* duendes de las gradas                    */

#define DUENDE_DIST_X         (-0.95f) /* el duende va detras de su caracol (x)    */
#define DUENDE_DESPL_Z          0.22f  /* y un poco hacia la camara                */

#define SPRITE_FPS_REPOSO       4.0f
#define SPRITE_FPS_MOVIMIENTO  10.0f

/* Color clave del torso de los duendes (se reemplaza al dibujar). */
#define DUENDE_CLAVE_R 255
#define DUENDE_CLAVE_G 0
#define DUENDE_CLAVE_B 255

#endif
