# Manual del proyecto — La Gran Carrera de Caracoles

Este manual explica cómo funciona el juego, cómo compilarlo y cómo editarlo sin romper las reglas
del PDF. Si solo quieres compilar, salta a la sección 2.

![Escena general](captura_general.png)

---

## 1. La idea en 60 segundos

El proyecto separa la lógica de carrera, su presentación y el audio:

```
        MUNDO MATEMÁTICO (académico, verificable)          MUNDO VISUAL (indie, editable)
        ┌──────────────────────────────────────┐          ┌──────────────────────────────┐
        │ core/random   generador + semillas   │          │ rendering/leaf     la hoja   │
        │ race/race     tiradas y acumulación  │  LEE ──► │ rendering/environment bosque │
        │ race/ranking  Bubble Sort + desempate│  (const) │ rendering/camera   cámara    │
        │ race/report   salida en texto        │          │ rendering/renderer pantalla  │
        │ core/pacing   duración de las fases  │          │ rendering/sprites  sprites 2D│
        │                       snail_actor, gnomes, crowd │
        └──────────────────────────────────────┘          └──────────────────────────────┘
                         ▲                                              ▲
                         └──────────────── main.c ──────────────────────┘
                               (máquina de estados y flujo de juego)
```

**Regla de oro:** el mundo visual recibe `const Race *` (solo lectura). Nada de lo que se dibuje, anime
o pause puede cambiar un resultado. Los cálculos viven en `src/race/` y `src/core/random.*`; el
gestor de audio solo recibe eventos de la máquina de estados y no modifica la carrera.

---

## 2. Compilar y ejecutar

### Probar solo la lógica (sin gráficos, sin raylib)

```
make test            # 1 876 075 comprobaciones del motor + prueba de duración
make demo            # carrera completa por consola, semilla automática
./build/cli_demo 20261201123456     # misma semilla => mismo resultado siempre
```

### Juego gráfico — Windows (lo más simple: CMake)

1. Instala **w64devkit** (compilador MinGW) y **CMake**.
2. En una terminal de w64devkit, dentro de la carpeta del proyecto:

```
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build
build\caracol.exe
```

CMake descarga y compila raylib 5.5 solo la primera vez (necesita Internet **al compilar**, no al jugar).
Si ya tienes raylib instalado, CMake lo usa en vez de descargarlo.

Alternativa sin CMake: descarga `raylib-5.5_win64_mingw-w64.zip`, descomprímelo y ejecuta
`make game RAYLIB_DIR=C:/ruta/raylib-5.5_win64_mingw-w64`.

### Juego gráfico — Linux

```
sudo apt install build-essential cmake libgl1-mesa-dev libx11-dev libxrandr-dev \
                 libxinerama-dev libxcursor-dev libxi-dev
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/caracol
```

> Verificación actual: compilación Windows y pruebas `engine` / `pacing` correctas. La secuencia
> completa de carrera y podio todavía requiere una revisión visual interactiva.

El audio es opcional: deja los archivos WAV con los nombres indicados en `assets/sonidos/LEEME.md`.
Si aún no están, el juego funciona en silencio.

### Modos de juego y controles

| Tecla | Acción |
|---|---|
| `↑` / `↓`, `ENTER` | Menú: elegir carrera lógica, carrera real o pista personalizada |
| `ENTER` | En pista personalizada, iniciar la carrera |
| `[` / `]` | Ajustar la longitud de la pista personalizada |
| `R` | Alternar el modo de carrera personalizada entre lógica y real |
| `ESPACIO` / `ENTER` | Avanzar desde la presentación o el podio |
| `ESC` | Pausar/reanudar; volver al menú desde resultados |
| `M` | Desde pausa, regresar al menú |
| `N` / `ENTER` | Desde resultados, iniciar otra carrera |
| `F11` | Pantalla completa |

**Carrera lógica** muestra las operaciones y los mensajes de cada tirada. **Carrera real** conserva el
ritmo de la carrera, pero evita interrumpirla con mensajes por lanzamiento. La secuencia incluye una
presentación animada, cuenta regresiva, carrera y podio.

La presentación inicial dura 7 segundos y alterna cortes bruscos con movimientos suaves entre los
planos general, salida, seguimiento, carril y meta. En cada ronda, las primeras tres tiradas siguen
suavemente a los jugadores; las últimas dos usan la vista general. El podio ocurre en un escenario
oscuro separado de la pista: tres haces móviles apuntan al siguiente puesto antes de revelar cada
finalista. Los ganadores miran de frente y sus duendes quedan debajo. 28 espectadores rodean el
escenario, principalmente en los costados y el fondo para mantener despejado el podio; sus camisetas
usan colores más vivos. Al aparecer el primer lugar, algunos aplauden y otros saltan. Después se
entrega un diploma con el nombre del ganador, sus resultados y la clasificación, acompañado de una
lluvia breve de confeti con colores aleatorios.

### Herramientas de prueba

En el menú, ingresa el código Konami para desbloquear la sala de pruebas:
`↑ ↑ ↓ ↓ ← → ← → B A`. Dentro de ella, `↑` / `↓` seleccionan un efecto y `ENTER` lo reproduce;
`G` abre la galería de sprites, `V` / `B` / `X` / `C` cambian el ánimo del público, y `1`–`4`
seleccionan planos General, Pelotón, Carril y Meta; `5` sigue al corredor activo. Las cajas de límites
de sprites solo se muestran en este modo. En la galería, `ESC` vuelve al modo tester.

Captura para arte o pruebas: `caracol --capture salida.png [plano 1-4] [tiradas] [pista_cm] [público 0-3] [giro_grados]`
(usa semilla fija, guarda un PNG y cierra).

---

## 3. El motor matemático (`src/core`, `src/race`)

### 3.1 Qué guarda una carrera (`Race`, en `race.h`)

Los **arreglos paralelos** que exige el PDF, indexados por carril (0 = Turbo … 4 = Relámpago):

```c
char nombres[5][20];   int distancias[5];   int tiempos[5];
```

Además guarda el historial (`avances[ronda][caracol]`, `tiempos_ronda[ronda][caracol]`) para poder
mostrar cada operación, y dos generadores aleatorios (ver 3.3). Los carriles **nunca se reordenan**:
el ordenamiento trabaja sobre una copia (`Ranking`).

### 3.2 Una tirada: `race_roll()`

```c
RaceStatus race_roll(Race *r, int caracol, RollResult *out);
```

Hace, en este orden: valida que le toque a ese caracol → saca el avance (1..10) → saca los minutos
de la ronda → `distancia = previa + avance` → acumula tiempo → rellena `RollResult`
(`avance`, `distancia_previa`, `distancia_nueva`, …) que es justo lo que la interfaz muestra como
*«Tirada 7 cm · Operación 0 + 7 = 7 cm»*.

**Protección anti-duplicados:** las tiradas deben ir en orden (ronda 1: carril 0,1,2,3,4; ronda 2: …).
Una llamada repetida o fuera de orden devuelve `RACE_ERR_ORDEN` y **no consume números aleatorios ni
cambia nada** (hay una prueba que compara el struct byte a byte). Por eso pausar, repetir una
animación o redibujar no puede generar tiradas: solo cuando el estado del juego llama a
`race_roll()` ocurre un cálculo.

### 3.3 Aleatoriedad y semillas (`core/random.*`)

- Se usa **SplitMix64** propio en vez de `rand()`, porque `rand()` da números distintos en Windows
  (MinGW) y Linux (glibc). Con SplitMix64, *misma semilla ⇒ misma carrera en cualquier sistema*.
- `rng_range(lo, hi)` es uniforme y sin sesgo (rechazo de valores sobrantes).
- **Dos flujos independientes** salen de la misma semilla: uno para los avances, otro para los
  tiempos. Cambiar la política de tiempos nunca altera un avance (hay una prueba).
- `seed_from_clock()` → `AAAAMMDDhhmmss*1000 + ms`, ej. `20261201123456789`. Se llama **una vez por
  partida**. `seed_parse()` valida semillas manuales (solo dígitos, que quepan en 64 bits).
- El **RNG decorativo** (posición de flores, rocío…) usa semillas fijas propias y `rng_unit()`.
  **Nunca** se usa para nada de la carrera.

### 3.4 Tiempos y desempate

El PDF pide guardar un tiempo y usarlo para desempatar, pero no dice cómo se calcula. Política
elegida (cámbiala en `race_roll()` si prefieres otra):

- Cada tirada también registra cuántos **minutos** tardó el caracol en esa ronda: entero de 20 a 30.
- Se acumulan: total entre 1 h 40 min y 2 h 30 min (parecido a los «2 h / 2.30 h» del ejemplo).
- Es tiempo **simulado y reproducible**, no tiempo de animación ni de fotogramas.
- No se inventan diferencias para evitar empates. Si distancia **y** tiempo son iguales, se mantiene
  el orden original y se informa como **empate total** (`DESEMPATE_EMPATE_TOTAL`,
  `Ranking.cantidad_campeones`).

### 3.5 Ranking: Bubble Sort (`race/ranking.*`)

- `ranking_bubble_sort()` son dos bucles anidados (sin `qsort`). Compara con
  `ranking_a_va_despues()`: menos distancia va después; con igual distancia, más tiempo va después.
- `intercambiar()` mueve **a la vez** nombre, distancia, tiempo e id → no se pierde la correspondencia.
- Solo intercambia con comparación **estricta**, por eso es estable.
- `ranking_from_race()` copia, ordena y calcula lo que necesita el podio: diferencia con el primero,
  tipo de desempate entre posiciones vecinas y, opcionalmente, la traza de intercambios
  (`SortTrace`) para animar el algoritmo paso a paso.

### 3.6 Salida textual (`race/report.*`)

`report_roll`, `report_round_state`, `report_sort_trace`, `report_ranking` imprimen en el formato del
PDF (`POSICIÓN | NOMBRE | DISTANCIA | TIEMPO`). Sirven como verificación independiente de la interfaz.

### 3.7 Ritmo de la partida (`core/pacing.*`)

Todas las duraciones de presentación están en `pacing_default()`:

| Fase | s | | Fase | s |
|---|---|---|---|---|
| Intro | 6.0 | | Cálculo del ranking | 3.5 |
| Tirada: preparación + revelado | 0.55 + 0.45 | | Podio | 9.0 |
| Resumen de ronda | 2.0 | | Resultados finales | 6.0 |

Total a velocidad 1.0 = **59.5 s** (`tests/test_pacing.c` exige que quede entre 55 y 65 s).
`speed` multiplica todo (futura opción de configuración). Es solo presentación: no afecta a `race.c`.

### 3.8 La pista de 100 cm (ojo)

El PDF dice 1 m de hoja, pero 5 rondas × 10 cm = **50 cm máximo**. Nadie llega a la meta física y la
carrera termina igual al cerrar la ronda 5. La longitud de la pista (`pista_cm`) es **solo escala
visual**; está advertido en `config.h`. No uses `pista_cm` para escalar ni recortar distancias.

---

## 4. El mundo visual (`src/rendering`)

![Plano de pelotón](captura_peloton.png)

### 4.1 Estilo y cómo se logra (`palette.h`, `renderer.c`)

- **3D a baja resolución:** la escena se dibuja en una textura pequeña (~270 px de alto, cada pixel
  se amplía ×3 en 720p, ×4 en 1080p) con filtro de punto. Eso da píxeles gruesos y combina con los
  sprites 2D que dibujes tú. Si prefieres más nítido, sube `TARGET_INTERNAL_H` en `renderer.c`.
- **Paleta terrosa** (salvia, ocre, terracota, violeta apagado) definida en `palette.h`. Para cambiar
  el aspecto del juego, empieza por ahí.
- **Sin shaders:** el sombreado está horneado en colores de vértice, la niebla se calcula por
  distancia (`pal_fog`), las sombras son manchas oscuras. Es robusto en cualquier GPU.
- **Detalles hechos a mano:** líneas de carril con temblor, trazos de tiza irregulares, tablones
  levemente desordenados, grano de papel y viñeta encima.
- Se compone en tres pasos por fotograma: `renderer_draw_scene` (3D → textura), `renderer_blit`
  (amplía + viñeta + grano) y luego la **interfaz 2D a resolución nativa**, así el texto siempre es
  legible sin importar la cámara.

### 4.2 La hoja (`leaf.*`)

- Malla generada por código: cuadrícula cuyo ancho sigue la silueta de una hoja (puntas finas, lóbulos
  suaves) con relieve: bordes curvados, nervadura central, nervaduras laterales, hoyuelos y bultos
  (los 18 de `bumps[]`, siempre iguales). Cada triángulo lleva su color ya iluminado.
- **Pintura:** franjas de los 5 carriles, divisorias (continuas en los bordes, a trazos entre
  carriles), línea de salida y meta de ajedrez. Va en una segunda malla apenas sobre la hoja.
- **Mapeo distancia → mundo:** `leaf_x_for_cm(cm)` = `x_start + cm * 0.1`. `leaf_lane_z(i)` da el
  carril. `leaf_height(x, z)` da la altura de la hoja en cualquier punto (para apoyar cosas encima).
- Ejes: X = dirección de la carrera, Y = arriba, Z = profundidad (carril 0 lejos, carril 4 cerca).
- La hoja se ensancha sola si la pista es larga para que siempre quepan los 5 carriles.

### 4.3 El bosque (`environment.*`)

Todo se crea en `env_init()` con una semilla fija. Contiene: troncos y copas lejanos (con niebla),
arbustos, **gradas de madera** (4 filas), peciolo, postes con banderines de salida y meta, flores,
hongos y pasto en el margen de la hoja, helechos de primer plano, **gotas de rocío**, y partículas
(polen, polvo, hojitas) movidas por un **viento** (`env_wind`) que también mece pasto, flores,
helechos y banderines.

`env->slots[]` ya trae ~200 posiciones de asiento (`pos`, `fila`, `variante`) listas para colocar
espectadores en la Etapa 4.

### 4.4 La cámara (`camera.*`)

Cada plano (`ShotId`) calcula una pose objetivo; la cámara real se acerca con **suavizado
exponencial**, por eso los cambios nunca son bruscos. Se suma una respiración suave y un temblor
(`cam_shake`). Planos: **General** (toda la hoja), **Pelotón** (de la salida al líder, con zoom que
sigue al que va primero), **Carril** (acercamiento) y **Meta**. Se ajusta con `fit_distance()` al
ancho de ventana, así que funciona en cualquier proporción.

### 4.5 Sprites y personajes (Etapa 4)

**Dos pases de dibujo** (`renderer_draw_frame`):

1. **Mundo** (hoja, bosque, sombras): baja resolución, ampliado con filtro de punto → look pixelado.
2. **Sprites** (caracoles, duendes, público): resolución **nativa**, para conservar la calidad de tu arte
   (hasta 512×512). Antes se rellena el buffer de profundidad con el mundo *sin pintar color*, así una
   flor o un tablón del frente puede tapar a un sprite. Los sprites se dibujan de lejos a cerca, con
   prueba de profundidad pero sin escribirla. Después van viñeta y grano sobre todo.

Texturas: alfa premultiplicado + mipmaps (sin halos en los bordes ni parpadeo al alejarse).
El sprite es **vertical** y solo gira alrededor de Y para mirar a la cámara (estilo DOOM).

**Recolor del torso magenta** (`sprites.c`, un solo shader, sin duplicar texturas): cada pixel
"magenta" (#ff00ff y sus bordes suavizados) se reemplaza por el color pedido; el resto del dibujo no
cambia. Se pide con el *color del vértice*: **blanco = no recolorear** (caracoles). Fórmula:
`m = clamp(min(r,b) − g)`, con una zona muerta de 0.15 para no confundir rosas suaves;
`color = color + m·(destino − magenta)`.
Consejo: evita rosas/violetas muy saturados en el resto del dibujo.

**Caracoles** (`snail_actor.*`): 3 orientaciones (`frente`, `derecha`, `atras`; `izquierda` = `derecha`
espejada) × 3 estados (`normal`, `esfuerzo`, `cansado`) × N fotogramas. La orientación se decide por
el ángulo entre la cámara y el caracol (que mira a +X) y, cerca de los límites, mezcla dos
orientaciones con fundido (±16°). La animación va más rápida mientras el caracol se mueve.

**Duendes de carrera** (`gnomes.*`, `RaceGnome`): uno por caracol, siempre de frente a la cámara, detrás
y un poco a un costado de su caracol (`DUENDE_DIST_X`, `DUENDE_DESPL_Z` en `sprite_config.h`).
Poses: `calculando` (reposo), `tirando`, `feliz`, `triste`. Su torso toma **el color de su caracol**.

**Público** (`crowd.*`): gnomos en los asientos que reserva `environment.c`; ~80 % ocupados. Cada
uno tiene variante de dibujo y color de torso fijos (semilla decorativa, jamás el RNG de la carrera).
Ánimos: `MIRANDO`, `ESPECTANTE`, `APLAUSO` (alternan `ap1`/`ap2`) y `CELEBRACION` (parte aplaude, parte
salta de pie). Al cambiar de ánimo cada gnomo reacciona con su propio retraso.

**Quién manda a quién:** la lógica (hoy `main.c`, luego la máquina de estados) llama a
`renderer_snail_state`, `renderer_gnome_pose` y `renderer_crowd_mood`. Son **solo visuales**: nunca
devuelven nada ni tocan `Race`. El estado del caracol se *deriva* del resultado de la tirada, nunca al revés.

**Carga de arte** (`core/assets.*`): busca la carpeta `assets` en `CARACOL_ASSETS`, `./assets`,
`../assets`, `../../assets` o junto al ejecutable. Si falta un archivo usa un respaldo y no se cierra:
orientación → `derecha`; estado → `normal`; caracol sin carpeta → `assets/caracoles/test/`; sin nada →
placeholder (caracol con borde magenta a cuadros; duendes con marco cian y torso `#ff00ff`, así el
recolor se prueba sin arte). Mientras un caracol use `test` o placeholder, lleva una banderita de su
color para distinguir los carriles. Detalle de carpetas y nombres: `docs/GUIA_ARTE.md`.

### 4.6 Sala de pruebas (`galeria.*`)

Tecla `G`: un espacio 3D grande con suelo cuadriculado (1 cuadro = 1 unidad) para ver **todo el arte
a la vez**, de izquierda a derecha: **1** caracoles (5 nombres × 3 estados × 4 vistas, más una fila
AUTO que elige la vista según la cámara), **2** duendes de carrera (con el color de cada caracol),
**3** duendes de gradas (variantes × 5 poses, más una tira con todos los colores de torso) y **4**
escala (regla en unidades, carril de 1.3 y un caracol y dos duendes junto a las alturas de
`sprite_config.h`). Cada celda dice si usa **arte propio** (`N fot.`), un **respaldo** (`resp.`, en
rojo) o un **placeholder**, así sabes qué te falta dibujar.

Controles: `WASD` mover, `Q/E` bajar/subir, clic derecho + ratón para mirar, rueda para acercar,
`SHIFT` rápido, `1–4` saltar a una zona, `F` cambiar fondo (gris, crema, verde, negro, blanco: sirve
para revisar bordes del arte), `ESPACIO` pausa la animación y `[` `]` avanzan fotograma a fotograma.
La sala no toca la carrera. Captura: `caracol --galeria salida.png [zona 1-4]`.

---

## 5. Recetas: cómo editar sin romper nada

| Quiero… | Edita |
|---|---|
| Cambiar colores del juego | `palette.h` |
| Más/menos pixelado | `TARGET_INTERNAL_H` en `renderer.c` |
| Que la partida dure más/menos | `pacing_default()` en `core/pacing.c` (y revisa `make test`) |
| Otra política de tiempos | la llamada a `rng_range(&r->rng_tiempo, …)` en `race_roll()` y `TIEMPO_RONDA_*` en `config.h` |
| Más flores, hongos, arbustos | constantes `ENV_MAX_*` en `environment.h` y `build_*` en `environment.c` |
| Mover la luz | `light_factor()` y la mancha de sol en `leaf.c` / `draw_sky()` |
| Un plano de cámara nuevo | agregar un valor a `ShotId` y un `case` en `compute_goal()` (`camera.c`) |
| Tamaño de caracoles / duendes en pantalla, posición del duende | `sprite_config.h` |
| Colores de torso de las gradas | `PAL_TORSOS` en `palette.h` |
| Cuántos asientos se llenan, estilos del público | `crowd_init()` / `crowd_queue()` en `crowd.c` |
| Límites de la pista personalizada | `PISTA_CUSTOM_MIN_CM` / `MAX` en `config.h` |

**Nunca toques** para efectos visuales: `AVANCE_*`, `NUM_*` en `config.h`, ni nada dentro de
`race.c`/`ranking.c`. Si algo visual necesita un dato nuevo de la carrera, léelo de `Race`; no lo
calcules aparte.

---

## 6. Pruebas

`make test` ejecuta:

- `tests/test_engine.c`: 5 participantes fijos; exactamente 5 rondas; 500 000 tiradas en 1..10
  con distribución ≈ uniforme; acumulación; Bubble Sort (50 000 casos con empates forzados:
  permutación, orden, estabilidad, correspondencia nombre↔distancia↔tiempo); desempates (todos
  distintos, dos iguales, cinco iguales, empate total); semillas (misma semilla ⇒ mismo resultado,
  semillas inválidas, desbordamiento); guardas anti-tirada duplicada.
- `tests/test_pacing.c`: duración total 55–65 s.

Lo visual se verifica mirando capturas (`--capture`); en la Etapa 4 se comprobaron con arte de prueba: carga de PNG, recolor del torso, orientaciones (frente, detrás, izquierda espejada y fundido), estados del público y respaldos sin arte. Aún **no hay pruebas** para: apuestas,
`jugador.caracol`, copiar semilla, recursos faltantes y pausa en animación (dependen de etapas
futuras).

---

## 7. Qué falta (hoja de ruta)

| Etapa | Contenido | Estado |
|---|---|---|
| 1–2 | Plan y motor matemático | Hechas, probadas |
| 3 | Escenario 3D, cámara, ambiente | **Hecha** (este manual) |
| 4 | Sprites direccionales, caracoles animados, duendes de carrera y público | **Hecha** (con placeholders y arte de prueba) |
| 4b | Sala de pruebas de sprites | **Hecha** |
| 5 | Tiradas guiadas por los duendes; visualización de cada operación | **Hecha** |
| 6 | Menú, HUD, configuración y pausa | **Hecha** |
| 7 | Audio WAV opcional | **Soporte integrado**; falta añadir los archivos de sonido |
| 8 | `jugador.caracol` y apuestas | Pendiente |
| 9 | Podio estilo Smash, diploma | **Hecha** |
| 10 | Pruebas finales, optimización | En cierre |

### Limitaciones conocidas hoy

- Verificado solo en Linux con render por software (~35–40 FPS en esa prueba; en una GPU real debería
  ir mucho mejor, pero **no lo he medido**).
- Los helechos de primer plano casi no se ven con el plano General; ajusta su posición en
  `build_plants()` si quieres más marco.
- El pase de profundidad dibuja el mundo dos veces (una sin color). Es barato hoy; si hiciera falta
  optimizar, basta dibujar ahí solo hoja y gradas.
- Los sprites usan la ventana nativa y el mundo una textura redondeada hacia arriba: puede haber
  ~1–2 px de desajuste en los bordes de la pantalla (solo afecta a la oclusión en los bordes).
- Un duende de carrera junto a su caracol puede solaparse con el carril vecino en planos cercanos;
  se ajusta con `DUENDE_DIST_X` / `DUENDE_DESPL_Z`.
- Los WAV aún no están incluidos: el gestor los omite y muestra el juego en silencio hasta que se agreguen.
- Falta implementar `jugador.caracol` y apuestas, según los requisitos pendientes del proyecto.
- La interacción completa del juego requiere validación manual en el equipo de destino; las pruebas
  automatizadas actuales cubren el motor de carrera y los tiempos del modo real.
