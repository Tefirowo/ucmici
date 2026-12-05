# La Gran Carrera de Caracoles

Videojuego 3D en C99 y raylib basado en el taller de ordenamiento de la UCM
Talca. El arte temporal es procedural; los sprites y sonidos definitivos pueden
incorporarse posteriormente sin cambiar las reglas de carrera.

## Reglas académicas implementadas

- Cinco participantes fijos, cinco rondas y cinco avances por ronda.
- Cada avance se obtiene del generador pseudoaleatorio y está entre 1 y 10 cm.
- Las distancias se acumulan en `Race.distances`.
- Nombres, distancias, tiempos e identificadores se guardan en arreglos
  paralelos en `src/race/race.h`.
- `race_sort_bubble` en `src/race/race.c` aplica Bubble Sort e intercambia todos
  los datos paralelos. Cuando distancia y tiempo coinciden, el orden original
  se conserva.
- El modo normal usa una hoja de 100 cm. Las cinco rondas permiten como máximo
  50 cm; por ello la meta puede quedar lejos al concluir. La carrera termina
  por regla al final de la quinta ronda, no al llegar a la meta. La longitud
  personalizada solo modifica el dibujo y la escala de la pista; no altera
  ningún cálculo ni clasificación.
- El cronómetro de clasificación usa el reloj monotónico de raylib durante la
  carrera activa y excluye las pausas. Como los cinco caracoles compiten en las
  mismas cinco rondas y no hay tiempos individuales de llegada, todos reciben
  la marca común al cierre de la carrera. El tiempo no se inventa a partir del
  FPS ni de las animaciones; por tanto, un empate de distancia también queda
  empatado por tiempo, conserva su orden estable y no proclama un campeón
  único.

El número se calcula una sola vez cuando termina la animación de tirada. En
pantalla, antes de ese momento, solo se muestra que el duende está calculando.
El orden de avance es fijo: ronda por ronda, Turbo, Rayo, Chispa, Bombón y
Relámpago. El sistema rechaza una llamada repetida o fuera de orden.

## Semillas

Se usa un generador congruencial lineal de 32 bits con aritmética `uint32_t`
definida por C. Una semilla de 64 bits se mezcla para inicializar el estado.
La misma semilla produce los mismos avances con esta implementación. La
reproducibilidad se garantiza para una misma versión del algoritmo, no entre
generadores distintos.

El modo normal mezcla fecha y hora local con `clock()` y mezcla esos datos para
crear una semilla de 64 bits. El modo personalizado valida e incorpora un
entero decimal. En resultados, `C` copia la semilla al portapapeles. La semilla
se imprime también en la salida de consola y se guarda como último resultado.

## Compilación

Requisito: raylib instalada para el compilador C elegido.

### Windows con MinGW-w64 / MSYS2 UCRT64

En una terminal UCRT64 con raylib instalada:

```sh
gcc -std=c99 -O2 -Wall -Wextra -Wpedantic -I. \
  main.c src/core/game.c src/core/random.c src/race/race.c \
  src/persistence/player.c src/rendering/renderer.c \
  -o caracol-game.exe -lraylib -lopengl32 -lgdi32 -lwinmm
```

O usa CMake desde la terminal configurada con MinGW:

```sh
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build
ctest --test-dir build --output-on-failure
```

### Linux con GCC

Instala el paquete de desarrollo de raylib de la distribución y las
dependencias OpenGL/X11 correspondientes:

```sh
gcc -std=c99 -O2 -Wall -Wextra -Wpedantic -I. \
  main.c src/core/game.c src/core/random.c src/race/race.c \
  src/persistence/player.c src/rendering/renderer.c \
  -o caracol-game -lraylib -lm -lpthread -ldl -lrt -lX11
```

También se puede compilar y probar con:

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

`make` y `make test` usan las mismas bibliotecas de plataforma. Si raylib no
está en una ruta estándar, define `RAYLIB_CFLAGS` y `RAYLIB_LIBS`.

## Estructura

```text
main.c
config.h
src/
  core/       estados de juego, secuencia aleatoria
  race/       participantes, tiradas, acumulación y Bubble Sort
  rendering/  cámara 3D, escenario, sprites, HUD y audio opcional
  persistence/archivo de texto del jugador
assets/
  snails/     sprites opcionales
  audio/      música y efectos opcionales
saves/
tests/
```

## Sprites y audio

El juego genera caracoles de reemplazo si aún no existen sprites. Para
incorporar animaciones, crea carpetas por participante y dirección:

```text
assets/snails/Turbo/1/frame_00.png
assets/snails/Turbo/1/frame_01.png
assets/snails/Turbo/2/idle.png
...
assets/snails/Relampago/4/frame_00.png
```

Las direcciones `1..4` significan derecha, frente, izquierda y atrás. Se cargan
hasta 16 imágenes contiguas `frame_00.png`, `frame_01.png`, etc.; si no hay
fotogramas, se intenta `idle.png`. Bombón y Relámpago usan los nombres de
carpeta ASCII `Bombon` y `Relampago` para evitar problemas de rutas en Windows.
El fotograma se selecciona según el ángulo cámara-caracol y se anima
independientemente de la lógica de carrera.

El audio es opcional y no se sintetizan reemplazos. Se buscan:
`assets/audio/menu.ogg`, `race.ogg`, `victory.ogg`,
`click.wav`, `roll.wav`, `reveal.wav`, `round.wav`, `victory.wav`,
`defeat.wav` y `crowd.wav`. La ausencia de cualquiera de estos archivos no
impide iniciar el juego. Hay controles independientes de volumen para música,
efectos y público.

## Persistencia y apuestas ficticias

El archivo de texto `saves/jugador.caracol` almacena nombre, puntos virtuales,
desbloqueo, partidas, última semilla y resultado, el resultado de la última
apuesta (caracol elegido, monto y desenlace), apuestas y volúmenes. Si no
existe, comienza con 100 puntos y apuestas bloqueadas. Se desbloquean al
completar la primera carrera y se mantienen bloqueadas durante esa primera
sesión. Un archivo corrupto se detecta y el juego continúa con valores iniciales.

Las apuestas son internas y opcionales. Se descuenta el monto al confirmar; una
victoria devuelve un total bruto de 2x la apuesta, una derrota la pierde y un
empate exacto en el primer puesto reembolsa la apuesta. Solo se liquida una vez
por carrera. Apostar nunca consume ni modifica valores aleatorios.

## Controles

- Menú: flechas o ratón, `Enter` seleccionar, `Esc` salir/volver.
- Personalizada: `Tab` elegir campo, flechas para longitud, escribir semilla,
  `Enter` iniciar.
- Carrera: `P` o `Esc` pausar/reanudar, `Espacio` acelerar la presentación,
  flechas arriba/abajo cambiar su velocidad.
- Resultados: `C` copiar semilla, `Enter` ver el podio.
- Podio: `Enter` mostrar el diploma.
- Configuración: flechas para seleccionar/ajustar, `F` pantalla completa,
  `R` cambiar resolución, `Enter` guardar.

El HUD presenta cada tirada real, la operación de suma y las distancias. La
salida de consola incluye cada estado de ronda y el ranking final. Las pruebas
`tests/test_race.c` y `tests/test_player.c` verifican rangos, acumulación,
reproducibilidad, Bubble Sort, desempate, estabilidad y carga/guardado/corrupción
del archivo.
