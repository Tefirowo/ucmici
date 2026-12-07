# Guía de arte (Etapa 4)

## Reglas generales
- PNG RGBA, fondo transparente, **máximo 512×512 px**. Pueden tener resoluciones distintas entre
  personajes, pero **todos los PNG de un mismo personaje/variante deben tener el mismo lienzo**
  (mismo ancho y alto) con los **pies abajo, centrados**. Así no "saltan" al cambiar de fotograma.
- El tamaño en el juego no depende de los píxeles: se fija por **alto en el mundo** en
  `src/rendering/sprite_config.h` (`SPRITE_ALTO_CARACOL`, `SPRITE_ALTO_DUENDE`, `SPRITE_ALTO_GRADAS`).
  El ancho sale de la proporción de tu lienzo.
- Se dibujan a resolución nativa, con suavizado y mipmaps (no pixelados). Evita bordes de 1 px muy
  finos: al alejarse la cámara se suavizan.
- Luz del escenario: arriba a la izquierda.

## Caracoles — `assets/caracoles/<Nombre>/<orientación>/<estado>_<n>.png`
- `<Nombre>`: `Turbo`, `Rayo`, `Chispa`, `Bombon`, `Relampago` (sin tildes).
- `<orientación>`: `frente`, `derecha` (mirando hacia la derecha), `atras` (también vale `detras`).
  **No hagas "izquierda"**: el juego espeja `derecha`.
- `<estado>`: `normal`, `esfuerzo`, `cansado`. `<n>`: 0, 1, 2… (cuantos fotogramas quieras, hasta 16).
- Los colores van **dibujados** en el arte; el juego no recolorea caracoles.
- Respaldos: orientación faltante → `derecha`; estado faltante → `normal`; caracol sin carpeta →
  `assets/caracoles/test/`; sin `test` → placeholder.
- **Prueba rápida**: un solo `assets/caracoles/test/normal_0.png` (sin subcarpetas) sirve para todos.
- Cómo se elige la orientación: según dónde está la cámara respecto al caracol (mira hacia +X).
  Entre dos orientaciones vecinas hay una mezcla suave (fundido) de ±16°.
- Cuándo se ve cada estado (lo decide la lógica, el arte solo lo ilustra): `normal` en general,
  `esfuerzo` con tiradas altas / ganador, `cansado` con tiradas bajas / último lugar.

## Duendes de las gradas — `assets/duendes/gradas/variante_<n>/`
Archivos: `mirando.png`, `espectante.png` (a punto de ganar), `depie.png` (celebración),
`ap1.png` (manos abiertas) y `ap2.png` (manos cerradas); ap1/ap2 se alternan al aplaudir.
- Cada gnomo = zapatos, parte de abajo (pantalón/falda…), **gorro rojo**, torso y lo demás.
- **Torso en `#ff00ff` exacto** (puede llevar sombreado en tonos de magenta; también se recolorea el
  suavizado de los bordes). El juego lo reemplaza por un color distinto en cada espectador
  (`PAL_TORSOS` en `palette.h`).
- Evita rosas/violetas muy saturados en el resto del dibujo: se confundirían con el magenta.
- `variante_1`, `variante_2`… = distintos dibujos de base (ropa, barba, etc.). Puedes saltar números;
  una carpeta sin PNG se ignora.

## Duendes de carrera — `assets/duendes/carrera/variante_<n>/`
Archivos: `calculando.png`, `tirando.png`, `feliz.png` (ganador), `triste.png` (perdedor).
Misma regla del torso `#ff00ff`: cada duende toma **el color de su caracol** (Turbo verde, Rayo azul,
Chispa amarillo, Bombón rosa, Relámpago rojo). El caracol `i` usa la variante `i mod (cantidad)`.

## Probar sin arte propio
- `python3 tools/generar_arte_prueba.py` crea `assets/caracoles/test/normal_0.png`.
- `python3 tools/generar_arte_prueba.py --completo C:\ruta\prueba` crea un set completo y luego:
  `set CARACOL_ASSETS=C:\ruta\prueba` y ejecuta el juego (Linux: `CARACOL_ASSETS=/ruta ./build/caracol`).
  Requiere Pillow (`pip install pillow`).
- Teclas de prueba: `,` y `.` giran la cámara (ver frente/detrás/izquierda); `V B X C` cambian el
  ánimo del público; `ESPACIO` tira.
