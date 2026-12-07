# Plan técnico — La Gran Carrera de Caracoles (C99 + raylib)

## 1. Requisitos del PDF → dónde se verifican en el código

| Requisito (PDF) | Implementación | Prueba |
|---|---|---|
| Regla 1: exactamente 5 caracoles | `NUM_CARACOLES` (config.h), `snail.c`, `race_init()` | `test_participantes` + `typedef assert_5_caracoles` |
| Regla 2: 5 rondas | `NUM_RONDAS`, `race_roll()` devuelve `RACE_ERR_TERMINADA` después | `test_rondas_y_rango` |
| Regla 3: avance aleatorio 1..10 cm | `race_roll()` → `rng_range(AVANCE_MIN_CM, AVANCE_MAX_CM)` | 500 000 tiradas, distribución ±3 % |
| Regla 4: acumular | `distancias[c] = previa + avance` en `race_roll()` | `test_acumulacion` |
| Regla 5: ranking mayor→menor | `ranking_bubble_sort()` | `test_bubble`, `test_ranking_desde_carrera` |
| Regla 6: empate → menor tiempo | `ranking_a_va_despues()` | `test_desempates` |
| Regla 7: ranking público en pantalla/consola | `report_ranking()` (texto) + podio (Etapa 9) | `tools/cli_demo.c` |
| Req. 5: mostrar estado de ronda (ej. “Estado de la ronda 2”) | `report_round_state()` | demo |
| Req. 6: arreglos paralelos nombre/distancia/tiempo | `Race.nombres/distancias/tiempos`, `Ranking.*` | revisar structs en race.h / ranking.h |
| Req. 7: ordenar sin perder correspondencia | `intercambiar()` mueve nombres, distancias, tiempos e ids | `test_bubble` (50 000 casos) |
| Req. 8: ranking con posiciones | `report_ranking()` | demo |
| Burbuja explícita (prototipo `ordenarBurbuja`) | `ranking_bubble_sort()` — dos bucles anidados, sin `qsort` | lectura del código |

## 2. Contradicciones / ambigüedades detectadas y decisión tomada

1. **Pista 100 cm vs. máximo 50 cm.** Con 5 rondas de 1..10 cm nadie pasa de 50 cm. Se mantiene la pista de 100 cm solo como escala visual; la carrera termina al cerrar la ronda 5. Documentado en `config.h` para que ningún cambio visual toque las distancias.
2. **“ANSI C” (título) vs. “C /99” (requisitos).** El propio código sugerido usa `for (int r...)`, que es C99. Se usa C99 (`-std=c99 -pedantic`).
3. **El PDF no define cómo se obtiene el tiempo.** Ver sección 3.
4. **`ordenarBurbuja` del PDF recibe solo nombres y distancias**, pero la regla 6 exige tiempo. Se amplía la firma con `tiempos` e `ids`.
5. **`rand()` no es reproducible entre plataformas** (glibc vs MinGW). Para que “misma semilla ⇒ mismos resultados” valga en Windows y Linux se usa SplitMix64 propio (permitido como “implementación equivalente”).
6. **C99 no tiene reloj de pared sub-segundo portable.** La semilla usa `AAAAMMDDhhmmss*1000 + ms` donde los ms salen de `clock()`; es lo único fraccional disponible sin depender de la plataforma.
7. **Sprites de 4 orientaciones con cámara lateral:** la cámara casi siempre verá el lado “derecha”. Las otras tres orientaciones aparecerán en introducción, podio, celebraciones y movimientos de cámara. Es correcto, pero conviene priorizar el arte de “derecha” y “frente”.
8. **Formato de tiempo del PDF** (“2h”, “2.30 h”) es ambiguo (¿decimal o h.mm?). Se muestra `H h MM min`.

## 3. Política de cronometraje (propuesta, ajustable)

- Cada tirada también registra el **tiempo que el caracol tardó en esa ronda**: entero de **20 a 30 minutos simulados**. Los 5 tiempos se acumulan (rango total 1 h 40 min – 2 h 30 min, coherente con los 2 h / 2 h 30 min del ejemplo del PDF).
- Los tiempos salen de un **segundo flujo pseudoaleatorio** derivado de la misma semilla (`semilla XOR constante`). Es independiente del flujo de avances: cambiar esta política jamás altera las distancias (probado en `test_semillas`).
- No es tiempo de animación ni de fotogramas; es tiempo de carrera simulado y reproducible.
- No se fabrican diferencias para evitar empates: si distancia **y** tiempo coinciden, se conserva el orden original de carriles (burbuja estable) y la interfaz debe mostrarlo como **empate total / campeones compartidos** (`Ranking.cantidad_campeones`, `DESEMPATE_EMPATE_TOTAL`).
- Si prefieres otra regla (p. ej. tiempo = f(distancia)), solo cambia la llamada a `rng_range(&r->rng_tiempo, ...)` en `race_roll()`.

## 4. Contrato motor ↔ animación (clave para pausas y duendes)

- La UI llama `race_roll(r, caracol, &resultado)` **en el instante** en que el duende “lanza”. El número no existe antes.
- Las tiradas se exigen **en orden** (ronda → carril 0..4). Una llamada repetida o fuera de orden devuelve `RACE_ERR_ORDEN` **sin consumir números aleatorios ni modificar el estado** (probado comparando el struct byte a byte).
- Pausar = dejar de llamar a `race_roll()`. Re-dibujar = leer `Race`/`RollResult`. Ninguna de las dos genera tiradas.
- Las apuestas (Etapa 8) solo leerán `Ranking`; no reciben puntero escribible a `Race`.

## 5. Arquitectura (se mantiene la propuesta, con estos ajustes)

- `src/core/timer.*` se pospone a la Etapa 3: el cronometraje de carrera ya vive en `race.c` (no depende de raylib); `timer` será el reloj de animaciones/delta time.
- `src/race/report.*` (nuevo): salida textual verificable exigida en la sección 16.
- `snail.c` guarda datos fijos (nombre, personalidad, color); los assets se resuelven por `carpeta_assets` (sin tildes, `Bombon`, `Relampago`).
- El motor compila sin raylib (`make test`), así la parte académica se puede entregar y probar sola.

## 6. Estado por etapas

| Etapa | Estado |
|---|---|
| 1. Análisis y plan | Hecha (este documento) |
| 2. Motor matemático | **Hecha y probada** (1 876 075 comprobaciones, 0 fallas) |
| 3. Escenario 3D | **Hecha** (hoja, bosque, gradas, cámara, viento; ver MANUAL.md) |
| 4. Sprites direccionales / personajes | **Hecha** (3 orientaciones + espejo, 3 estados, duendes con recolor, público; ver GUIA_ARTE.md) |
| 5. Tiradas con duendes | Hecha (automática, una tirada por estado) |
| 6. Interfaz | Hecha (menú, HUD, resúmenes y resultados) |
| 7. Audio | Pendiente (integración del usuario) |
| 8. Persistencia y apuestas | Pendiente |
| 9. Podio y presentación final | Hecha |
| 10. Pruebas finales, optimización, README completo | En cierre |

Pruebas del punto 22 que aún no se pueden ejecutar (dependen de etapas futuras): apuestas (9, 11, 15), jugador.caracol (10, 16, 17), copia de semilla (12), recursos faltantes (13), pausa en animación (18 de la lista de casos).
