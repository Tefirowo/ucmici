# Borrador: lógica del juego (para discutir, sin código todavía)

Objetivo: una **máquina de estados** que lleve la partida de principio a fin en ~60 s, sin que la
presentación pueda alterar un solo resultado.

## 1. Principios
1. **Lógica sin raylib** (`src/core/game.[ch]`, dentro de la librería `engine`). Recibe `dt` y un
   struct de entrada (botones ya traducidos) y expone el estado. Así se prueba en consola: se simula
   una partida entera con `dt` falsos y se comprueba todo.
2. **La presentación solo lee.** El renderer / audio / interfaz miran `Game` y consumen **eventos**
   (cola de `GameEvent`); nunca llaman a `race_roll()`.
3. **Una tirada = un instante.** `race_roll()` se llama exactamente una vez por tirada, desde el
   estado `GOBLIN_ROLL`, cuando su temporizador cruza el final de la animación de preparación.
4. **Pausa = dejar de avanzar el reloj de la partida.** Nada se dispara solo en pausa.
5. `pacing.speed` multiplica el `dt` de la lógica; cambia el ritmo, no los resultados.

## 2. Datos que posee `Game`
`Race race` · `Ranking ranking` · `Pacing pacing` · `Session` (modo, semilla, pista_cm) ·
`Player` (saldo, apuestas desbloqueadas, historial) · `Bet` (caracol, puntos, confirmada, procesada) ·
`state`, `state_t` (segundos en el estado) · `roll_actual` (carril 0..4) · `last_roll` (`RollResult`) ·
cola de eventos.

## 3. Estados y recorrido (nombres de tu lista)

```
INITIALIZING → MAIN_MENU → MODE_SELECTION ──(personalizada)──► CUSTOM_SETTINGS
                   │  └► SETTINGS / CREDITS / EXIT                   │
                   ▼                                                  ▼
             (apuestas desbloqueadas?) ── sí ──► BETTING ──► RACE_INTRO ◄──┘
                                          no ─────────────────► RACE_INTRO
RACE_INTRO → ROUND_START → GOBLIN_ROLL → RESULT_REVEAL ─┐ (repite carril 0..4)
                  ▲                                      ▼
                  └──────────── ROUND_SUMMARY ◄──── (5 tiradas hechas)
ROUND_SUMMARY → (ronda < 5) ROUND_START | (ronda = 5) RANKING_CALCULATION
RANKING_CALCULATION → PODIUM_PRESENTATION → FINAL_RESULTS → MAIN_MENU
RACE_PAUSED: se entra desde cualquier estado de carrera y se vuelve al mismo (guarda `estado_previo`).
```

| Estado | Qué hace la lógica | Qué muestra la presentación | Duración (a 1.0) |
|---|---|---|---|
| RACE_INTRO | Crea la `Race` con la semilla (una sola vez) | Presenta caracoles y duendes, cámara General | 6.0 s |
| ROUND_START | Fija `roll_actual = 0`, avisa "RONDA n/5" | Cartel de ronda, plano Pelotón | ~0.3 s |
| GOBLIN_ROLL | Espera la preparación; al cumplirse llama a `race_roll()` **una vez** y guarda `last_roll` | Duende "tirando", plano Carril, partículas | 0.55 s |
| RESULT_REVEAL | Nada (solo espera) | Número, operación `0 + 7 = 7 cm`, caracol avanza, público reacciona | 0.45 s |
| ROUND_SUMMARY | Nada | Tabla "Estado de la ronda n", líder resaltado | 2.0 s |
| RANKING_CALCULATION | `ranking_from_race()`; reproduce la traza de Bubble Sort paso a paso | Animación del ordenamiento | 3.5 s |
| PODIUM_PRESENTATION | Nada | Cámara al podio, poses feliz/triste, confeti, público celebra | 9.0 s |
| FINAL_RESULTS | Procesa la apuesta **una vez**, actualiza y guarda `jugador.caracol` | Tabla final, semilla (copiar), diploma | hasta que el jugador siga |

Total de carrera ≈ 59.5 s (ya lo verifica `test_pacing`).

## 4. Eventos (lógica → presentación)
`EV_RONDA_INICIA`, `EV_TIRADA_INICIA(carril)`, `EV_TIRADA_RESULTADO(RollResult)`, `EV_CAMBIO_LIDER`,
`EV_RONDA_TERMINA`, `EV_ORDEN_PASO(i)`, `EV_CARRERA_TERMINA`, `EV_APUESTA_RESUELTA`.

Mapa sugerido a lo que ya existe en el renderer:
- tirada ≥ 8 → caracol `esfuerzo`, público `APLAUSO` breve, leve sacudida · tirada ≤ 3 → `cansado`
- ronda 5 → público `ESPECTANTE` · fin de carrera → público `CELEBRACION`
- ganador → duende `feliz`; los demás `triste` (con empate total en 1.º: todos los campeones felices)

## 5. Reglas de oro (las comprobará un test headless)
- Exactamente 25 tiradas en el modo normal, nunca más, aunque se pause, se acelere o se salte la animación.
- Mismos resultados con la misma semilla, con cualquier secuencia de pausas y velocidades.
- Apostar o no apostar no cambia ningún valor de `Race`.
- La apuesta se procesa una vez (`Bet.procesada`) aunque se repita la entrada a `FINAL_RESULTS`.
- Primera ejecución: `BETTING` salta; al terminar la primera partida se desbloquea y se guarda.

## 6. Modo normal vs. personalizado
Misma máquina de estados. Solo cambia `Session`: normal = semilla de reloj y pista 100 cm;
personalizado = semilla opcional (validada con `seed_parse`) y largo visual 50–300 cm.

## 7. Decisiones pendientes (tuyas)
1. **Avance entre rondas:** automático (como está en `pacing`) o con tecla "continuar" opcional.
2. **Pago de apuestas** (propuesta): gana → recibe 5× lo apostado (neto +4×); pierde → −lo apostado.
   Con empate total en 1.º, si tu caracol está entre los campeones, gana.
3. **Dónde va la información de cada tirada:** panel lateral con las 5 operaciones, o globos sobre
   cada duende (o ambos).
4. **Saltar intro/animaciones:** ¿tecla para saltar? (afecta solo a la presentación).
5. **Pausa:** ¿ESC pausa y ofrece "volver al menú"?
