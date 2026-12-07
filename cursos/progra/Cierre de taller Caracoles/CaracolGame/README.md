# La Gran Carrera de Caracoles (C99 + raylib)

Proyecto basado en *El Juego: Carrera de Caracoles* (Taller de Ordenamiento, UCM-Talca 2026).
**Estado: cierre** — motor probado, modos lógico y carrera real, presentación animada, podio y
soporte de audio WAV opcional. Los archivos de sonido aún deben añadirse.

- Manual completo (cómo funciona y cómo editarlo): [docs/MANUAL.md](docs/MANUAL.md)
- Guía para tus dibujos (carpetas, nombres, tamaños, torso magenta): [docs/GUIA_ARTE.md](docs/GUIA_ARTE.md)
- Borrador de la lógica del juego (máquina de estados, para discutir): [docs/DISENO_LOGICA.md](docs/DISENO_LOGICA.md)
- Plan técnico y trazabilidad de requisitos del PDF: [docs/PLAN_TECNICO.md](docs/PLAN_TECNICO.md)
- Nombres y duraciones sugeridas de los sonidos: [assets/sonidos/LEEME.md](assets/sonidos/LEEME.md)

## Inicio rápido

    make test                      # lógica: pruebas del motor (sin raylib)
    make demo                      # carrera por consola

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build            # descarga raylib 5.5 si no está instalado
    ./build/caracol                # Windows: build\caracol.exe

Detalles para Windows (MinGW) y Linux en el manual, sección 2.
