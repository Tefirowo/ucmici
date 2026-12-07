/*
 * gnomes.h - Duendes (gnomos de patio): conjuntos de sprites y duendes de carrera.
 *
 * ARCHIVOS:
 *   assets/duendes/gradas/variante_<n>/   mirando, espectante, depie, ap1, ap2  (.png)
 *   assets/duendes/carrera/variante_<n>/  calculando, tirando, feliz, triste    (.png)
 *   <n> = 1, 2, 3... (puedes saltarte numeros; una carpeta sin PNG se ignora).
 *
 * COLOR: el TORSO se dibuja en magenta #ff00ff. El juego lo reemplaza:
 *   - gradas: cada espectador recibe un color de PAL_TORSOS (palette.h)
 *   - carrera: cada duende usa el color de SU caracol (race/snail.c)
 *   Evita rosas/violetas muy saturados en el resto del dibujo (zapatos,
 *   pantalon, gorro rojo, piel) porque el recolor los confundiria con el
 *   magenta. Los bordes suavizados del torso SI se recolorean bien.
 *
 * Todos los PNG de una variante deben tener el mismo lienzo (hasta 512x512).
 * Si falta un PNG se usa la primera pose de esa variante y, si no hay nada,
 * un placeholder con marco cian.
 */
#ifndef RENDERING_GNOMES_H
#define RENDERING_GNOMES_H

#include "raylib.h"
#include "config.h"
#include "rendering/sprites.h"

#define GNOME_MAX_VARIANTES 32
#define GNOME_MAX_POSES      5

typedef enum { GP_MIRANDO = 0, GP_ESPECTANTE, GP_DEPIE, GP_AP1, GP_AP2, GP_COUNT } GradasPose;
typedef enum { RP_CALCULANDO = 0, RP_TIRANDO, RP_FELIZ, RP_TRISTE, RP_COUNT } CarreraPose;

typedef struct {
    SpriteTex pose[GNOME_MAX_POSES];
} GnomeVariant;

typedef struct {
    GnomeVariant var[GNOME_MAX_VARIANTES];
    int n_var;
    int n_poses;
    int es_placeholder;
} GnomeSet;

void gnome_set_load_gradas(GnomeSet *s);
void gnome_set_load_carrera(GnomeSet *s);
void gnome_set_unload(GnomeSet *s);

/* --- Duende de carrera: acompana a su caracol --- */
typedef struct {
    int   pose;           /* CarreraPose */
    float restante;       /* s hasta volver a CALCULANDO (0 = permanente) */
    float x;              /* posicion visual suavizada */
    float bob;
} RaceGnome;

void race_gnome_init(RaceGnome *g, float x);
void race_gnome_set_pose(RaceGnome *g, CarreraPose p, float seconds);
void race_gnome_update(RaceGnome *g, float dt, float x_objetivo);
void race_gnome_queue(const RaceGnome *g, SpriteBatch *b, const GnomeSet *set,
                      int id_caracol, Vector3 pie);

#endif
