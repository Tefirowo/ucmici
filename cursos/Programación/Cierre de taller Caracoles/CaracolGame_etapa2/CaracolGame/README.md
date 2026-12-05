# La Gran Carrera de Caracoles (C99 + raylib)

Proyecto basado en *El Juego: Carrera de Caracoles* (Taller de Ordenamiento, UCM-Talca 2026).
**Estado actual: Etapa 2 — motor matemático** (sin gráficos todavía). Plan completo y trazabilidad
de requisitos: [docs/PLAN_TECNICO.md](docs/PLAN_TECNICO.md).

## Compilar y probar (Linux / MinGW)

    make test          # compila y ejecuta las pruebas del motor
    make all           # además compila el demo de consola
    ./build/cli_demo               # semilla automática (fecha y hora)
    ./build/cli_demo 20261201123456  # semilla manual: misma salida siempre

Con CMake: `cmake -B build && cmake --build build && ctest --test-dir build`.
En Windows con MinGW: `mingw32-make test` (o CMake con `-G "MinGW Makefiles"`).

## Estructura actual

    config.h                 constantes del PDF (no configurables)
    src/core/random.*        SplitMix64, semilla por reloj, validación de semillas
    src/race/snail.*         datos fijos de los 5 caracoles
    src/race/race.*          arreglos paralelos, tiradas, acumulación, tiempos
    src/race/ranking.*       Bubble Sort + desempate + datos para el podio
    src/race/report.*        salida textual verificable
    tests/test_engine.c      pruebas
    tools/cli_demo.c         carrera completa por consola
