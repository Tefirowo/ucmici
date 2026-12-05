/*
 * El Juego: Carrera de Caracoles  -  Taller de Ordenamiento (UCM Talca 2026)
 * C99 + raylib.  Todo el arte es procedural: reemplazar dibujarCaracol() /
 * dibujarDuende() por sprites cuando los tenga.
 *
 * Linux:   gcc main.c -o caracolitos -std=c99 -Wall -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
 * Windows: gcc main.c -o caracolitos.exe -std=c99 -Wall -lraylib -lopengl32 -lgdi32 -lwinmm
 *
 * Audio opcional (si el archivo no existe, simplemente no suena). Acepta .wav/.ogg/.mp3:
 *   assets/sfx/{click,dado,revela,ronda,swap,ranking,podio,fanfarria}
 *   assets/music/{menu,carrera,podio}
 */
#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>

#define NUM_CARACOLES 5
#define NUM_RONDAS    5
#define ANCHO         1280
#define ALTO          720
#define MAX_PART      700
#define PISTA_X0      250.0f
#define PISTA_X1      1130.0f
#define DIST_MAX      50.0f
#define CARD_Y0       150.0f
#define CARD_DY       82.0f
#define PI_F          3.14159265f

/* ------------------------------------------------------------------ */
/* Datos base                                                          */
/* ------------------------------------------------------------------ */
static const char *NOMBRES_BASE[NUM_CARACOLES] = { "Turbo", "Rayo", "Chispa", "Bombón", "Relámpago" };
static const Color COLORES_BASE[NUM_CARACOLES] = {
    { 80, 200,  90, 255 },  /* Turbo: verde    */
    { 70, 130, 230, 255 },  /* Rayo: azul      */
    {250, 215,  60, 255 },  /* Chispa: amarillo*/
    {250, 130, 190, 255 },  /* Bombón: rosa    */
    {230,  60,  60, 255 }   /* Relámpago: rojo */
};

typedef enum { ST_MENU, ST_REGLAS, ST_CARRERA, ST_ORDEN, ST_PODIO } Estado;
typedef enum { FASE_TIRO, FASE_REVELA, FASE_RONDA, FASE_FIN } FaseCarrera;

typedef struct {
    Vector2 p, v;
    float vida, max, tam, grav;
    Color c;
    bool activa;
} Particula;

typedef struct {
    Estado estado;
    float tEstado;
    bool salir;

    /* ARREGLOS PARALELOS (se ordenan juntos, sin perder correspondencia) */
    char  nombres[NUM_CARACOLES][20];
    int   distancias[NUM_CARACOLES];   /* cm acumulados            */
    int   tiempos[NUM_CARACOLES];      /* minutos acumulados       */
    Color colores[NUM_CARACOLES];
    int   ids[NUM_CARACOLES];          /* identidad original (para animar) */

    /* Visual, indexado por id original */
    float posX[NUM_CARACOLES];
    float mov[NUM_CARACOLES];
    float cardY[NUM_CARACOLES];
    float floatT[NUM_CARACOLES];
    int   floatVal[NUM_CARACOLES];
    int   ultAvance[NUM_CARACOLES];

    /* Semilla */
    unsigned int semilla;
    char semillaTxt[40];

    /* Carrera */
    int ronda, caracol;
    FaseCarrera fase;
    float tFase;
    int ultimoValor, ultimoMin;

    /* Ordenamiento (burbuja paso a paso) */
    int bi, bj, cmpA, cmpB, swaps;
    bool huboSwap, ordenado;
    float tPaso, tFinOrden;

    /* Podio */
    bool pod3, pod2, pod1;

    int menuSel;
    Particula part[MAX_PART];
} Juego;

/* ------------------------------------------------------------------ */
/* Utilidades                                                          */
/* ------------------------------------------------------------------ */
static unsigned int xs = 2463534242u;
static float azarf(void) {               /* azar "cosmético" (no toca rand()) */
    xs ^= xs << 13; xs ^= xs >> 17; xs ^= xs << 5;
    return (xs & 0xFFFFFF) / 16777215.0f;
}
static float azarR(float a, float b) { return a + (b - a) * azarf(); }
static float clamp01(float x) { return x < 0 ? 0 : (x > 1 ? 1 : x); }

static float easeOutBack(float x) {
    if (x <= 0) return 0;
    if (x >= 1) return 1;
    const float c1 = 1.70158f, c3 = c1 + 1.0f;
    float u = x - 1.0f;
    return 1.0f + c3 * u * u * u + c1 * u * u;
}

static void textoC(const char *s, int cx, int y, int sz, Color c) {
    DrawText(s, cx - MeasureText(s, sz) / 2, y, sz, c);
}
static void textoSombra(const char *s, int cx, int y, int sz, Color c) {
    int w = MeasureText(s, sz);
    DrawText(s, cx - w / 2 + 3, y + 3, sz, Fade(BLACK, 0.6f));
    DrawText(s, cx - w / 2, y, sz, c);
}
static void fmtTiempo(int min, char *out, size_t n) {
    snprintf(out, n, "%dh %02dm", min / 60, min % 60);
}

/* ------------------------------------------------------------------ */
/* Audio                                                               */
/* ------------------------------------------------------------------ */
typedef enum { S_CLICK, S_DADO, S_REVELA, S_RONDA, S_SWAP, S_RANKING, S_PODIO, S_FANFARIA, S_COUNT } Sfx;
typedef enum { M_MENU, M_CARRERA, M_PODIO, M_COUNT } Mus;

static const char *SFX_BASE[S_COUNT] = {
    "assets/sfx/click", "assets/sfx/dado", "assets/sfx/revela", "assets/sfx/ronda",
    "assets/sfx/swap", "assets/sfx/ranking", "assets/sfx/podio", "assets/sfx/fanfarria"
};
static const char *MUS_BASE[M_COUNT] = { "assets/music/menu", "assets/music/carrera", "assets/music/podio" };
static const char *EXT[3] = { ".wav", ".ogg", ".mp3" };

static Sound snd[S_COUNT];
static bool  sndOk[S_COUNT];
static Music mus[M_COUNT];
static bool  musOk[M_COUNT];
static int   musActual = -1;

static bool buscarArchivo(const char *base, char *out, size_t n) {
    for (int e = 0; e < 3; e++) {
        snprintf(out, n, "%s%s", base, EXT[e]);
        if (FileExists(out)) return true;
    }
    return false;
}
static void cargarAudio(void) {
    char ruta[160];
    for (int i = 0; i < S_COUNT; i++)
        if (buscarArchivo(SFX_BASE[i], ruta, sizeof ruta)) { snd[i] = LoadSound(ruta); sndOk[i] = true; }
    for (int i = 0; i < M_COUNT; i++)
        if (buscarArchivo(MUS_BASE[i], ruta, sizeof ruta)) {
            mus[i] = LoadMusicStream(ruta); mus[i].looping = true;
            SetMusicVolume(mus[i], 0.6f); musOk[i] = true;
        }
}
static void descargarAudio(void) {
    for (int i = 0; i < S_COUNT; i++) if (sndOk[i]) UnloadSound(snd[i]);
    for (int i = 0; i < M_COUNT; i++) if (musOk[i]) UnloadMusicStream(mus[i]);
}
static void tocar(Sfx s) { if (sndOk[s]) PlaySound(snd[s]); }
static void musica(int m) {
    if (m == musActual) return;
    if (musActual >= 0 && musOk[musActual]) StopMusicStream(mus[musActual]);
    musActual = m;
    if (m >= 0 && musOk[m]) PlayMusicStream(mus[m]);
}
static void actualizarMusica(void) {
    if (musActual >= 0 && musOk[musActual]) UpdateMusicStream(mus[musActual]);
}

/* ------------------------------------------------------------------ */
/* Partículas                                                          */
/* ------------------------------------------------------------------ */
static void nuevaParticula(Juego *g, Vector2 p, Vector2 v, float vida, float tam, float grav, Color c) {
    for (int i = 0; i < MAX_PART; i++) {
        if (!g->part[i].activa) {
            Particula q = { p, v, vida, vida, tam, grav, c, true };
            g->part[i] = q;
            return;
        }
    }
}
static void chispas(Juego *g, Vector2 p, int n, Color c, float vel) {
    for (int k = 0; k < n; k++) {
        float a = azarR(0, 6.2832f), s = vel * azarR(0.3f, 1.0f);
        Vector2 v = { cosf(a) * s, sinf(a) * s - vel * 0.4f };
        nuevaParticula(g, p, v, azarR(0.5f, 1.1f), azarR(2, 5), 400, c);
    }
}
static void confeti(Juego *g, int n) {
    Color pal[6] = { RED, GOLD, SKYBLUE, LIME, PINK, ORANGE };
    for (int k = 0; k < n; k++) {
        Vector2 p = { azarR(0, ANCHO), -10 };
        Vector2 v = { azarR(-60, 60), azarR(80, 220) };
        nuevaParticula(g, p, v, azarR(3, 5), azarR(4, 8), 60, pal[(int)(azarf() * 5.99f)]);
    }
}
static void actualizarParticulas(Juego *g, float dt) {
    for (int i = 0; i < MAX_PART; i++) {
        Particula *q = &g->part[i];
        if (!q->activa) continue;
        q->v.y += q->grav * dt;
        q->p.x += q->v.x * dt;
        q->p.y += q->v.y * dt;
        q->vida -= dt;
        if (q->vida <= 0) q->activa = false;
    }
}
static void dibujarParticulas(const Juego *g) {
    for (int i = 0; i < MAX_PART; i++) {
        const Particula *q = &g->part[i];
        if (q->activa) DrawCircleV(q->p, q->tam, Fade(q->c, clamp01(q->vida / q->max * 1.5f)));
    }
}

/* ------------------------------------------------------------------ */
/* Arte procedural (cámbiar por sprites cuando los tenga)             */
/* ------------------------------------------------------------------ */
static void fondoBosque(float t) {
    DrawRectangleGradientV(0, 0, ANCHO, ALTO, (Color){ 8, 26, 22, 255 }, (Color){ 28, 78, 48, 255 });
    for (int i = 0; i < 10; i++) {
        float sway = sinf(t * 0.4f + i) * 3.0f;
        DrawRectangle((int)(i * 150 + 40 + sway), 0, 36 + (i % 3) * 14, ALTO, (Color){ 14, 38, 30, 255 });
    }
    DrawRectangleGradientV(0, 0, ANCHO, ALTO, Fade(BLACK, 0.25f), Fade(BLACK, 0.0f));
    for (int i = 0; i < 40; i++) {
        float fx = fmodf(i * 97.0f + sinf(t * 0.5f + i) * 40.0f + ANCHO, (float)ANCHO);
        float fy = 100 + fmodf(i * 53.0f, ALTO - 200.0f) + cosf(t * 0.7f + i * 1.3f) * 30.0f;
        float a = 0.4f + 0.6f * (0.5f + 0.5f * sinf(t * 2.0f + i));
        Color lu = { 220, 255, 120, 255 };
        DrawCircleV((Vector2){ fx, fy }, 7, Fade(lu, a * 0.15f));
        DrawCircleV((Vector2){ fx, fy }, 2.5f, Fade(lu, a));
    }
}

/* x,y = centro del cuerpo, y = línea del suelo. e = escala. mov: 0..1 */
static void dibujarCaracol(float x, float y, float e, Color c, float t, float mov, bool der) {
    float s = der ? 1.0f : -1.0f;
    float bob = sinf(t * 10.0f) * 2.0f * e * mov;
    float squash = 1.0f + sinf(t * 9.0f) * 0.06f * mov;
    Color cuerpo = { 226, 196, 140, 255 }, sombra = { 170, 140, 95, 255 };
    Color osc = ColorBrightness(c, -0.35f);

    DrawEllipse((int)x, (int)(y - 8 * e + bob), 44 * e * squash, 12 * e, cuerpo);
    DrawCircleV((Vector2){ x + s * 40 * e, y - 16 * e + bob }, 12 * e, cuerpo);

    float w = sinf(t * 5.0f) * 4 * e;
    Vector2 b1 = { x + s * 44 * e, y - 24 * e + bob }, t1 = { x + s * 52 * e + w, y - 44 * e + bob };
    Vector2 b2 = { x + s * 38 * e, y - 24 * e + bob }, t2 = { x + s * 38 * e - w, y - 46 * e + bob };
    DrawLineEx(b1, t1, 2 * e, sombra);
    DrawLineEx(b2, t2, 2 * e, sombra);
    DrawCircleV(t1, 3.5f * e, BLACK);
    DrawCircleV(t2, 3.5f * e, BLACK);
    DrawCircleV((Vector2){ x + s * 44 * e, y - 18 * e + bob }, 2.2f * e, BLACK);

    Vector2 sc = { x - s * 6 * e, y - 34 * e + bob };
    DrawCircleV(sc, 30 * e, osc);
    DrawCircleV(sc, 26 * e, c);
    DrawRing(sc, 14 * e, 16 * e, 0, 360, 32, osc);
    DrawRing(sc, 6 * e, 8 * e, 0, 360, 24, osc);
    DrawCircleV((Vector2){ sc.x - s * 10 * e, sc.y - 12 * e }, 6 * e, Fade(WHITE, 0.35f));
}

static void dibujarDuende(float x, float y, float e, float t, float salto) {
    y -= salto;
    Color piel = { 240, 205, 170, 255 }, verde = { 40, 150, 70, 255 };
    DrawRectangleV((Vector2){ x - 9 * e, y + 12 * e }, (Vector2){ 18 * e, 18 * e }, (Color){ 120, 70, 40, 255 });
    DrawCircleV((Vector2){ x - 15 * e, y }, 5 * e, piel);
    DrawCircleV((Vector2){ x + 15 * e, y }, 5 * e, piel);
    DrawCircleV((Vector2){ x, y }, 14 * e, piel);
    DrawTriangle((Vector2){ x - 17 * e, y - 6 * e }, (Vector2){ x + 17 * e, y - 6 * e },
                 (Vector2){ x + sinf(t * 8) * 3 * e, y - 46 * e }, verde);
    DrawCircleV((Vector2){ x - 5 * e, y - 1 * e }, 2 * e, BLACK);
    DrawCircleV((Vector2){ x + 5 * e, y - 1 * e }, 2 * e, BLACK);
    DrawCircleV((Vector2){ x, y + 6 * e }, 2.5f * e, (Color){ 200, 90, 90, 255 });
}

static void dibujarCorona(float x, float y, float e) {
    DrawRectangleV((Vector2){ x - 26 * e, y }, (Vector2){ 52 * e, 10 * e }, GOLD);
    for (int k = -1; k <= 1; k++) {
        float cx = x + k * 17 * e;
        DrawTriangle((Vector2){ cx - 9 * e, y }, (Vector2){ cx + 9 * e, y }, (Vector2){ cx, y - 24 * e }, GOLD);
        DrawCircleV((Vector2){ cx, y - 25 * e }, 3 * e, RED);
    }
}

/* ------------------------------------------------------------------ */
/* Lógica del taller: semilla, burbuja, impresión por consola          */
/* ------------------------------------------------------------------ */
static void crearSemilla(Juego *g) {
    time_t ahora = time(NULL);
    struct tm *tm = localtime(&ahora);
    unsigned long long v = 0;
    if (tm) {
        v = (unsigned long long)(tm->tm_year + 1900) * 10000000000ULL
          + (unsigned long long)(tm->tm_mon + 1) * 100000000ULL
          + (unsigned long long)tm->tm_mday * 1000000ULL
          + (unsigned long long)tm->tm_hour * 10000ULL
          + (unsigned long long)tm->tm_min * 100ULL
          + (unsigned long long)tm->tm_sec;
        snprintf(g->semillaTxt, sizeof g->semillaTxt, "%04d-%02d-%02d %02d:%02d:%02d",
                 tm->tm_year + 1900, tm->tm_mon + 1, tm->tm_mday, tm->tm_hour, tm->tm_min, tm->tm_sec);
    } else {
        v = (unsigned long long)ahora;
        snprintf(g->semillaTxt, sizeof g->semillaTxt, "%llu", v);
    }
    g->semilla = (unsigned int)((v ^ (v >> 32)) * 2654435761ULL);
    srand(g->semilla);
}

/* ¿el caracol a debe ir antes que b?  Mayor distancia; empate -> menor tiempo */
static bool debeIrAntes(const Juego *g, int a, int b) {
    if (g->distancias[a] != g->distancias[b]) return g->distancias[a] > g->distancias[b];
    return g->tiempos[a] < g->tiempos[b];
}

static void intercambiar(Juego *g, int a, int b) {
    char tmpN[20];
    strcpy(tmpN, g->nombres[a]); strcpy(g->nombres[a], g->nombres[b]); strcpy(g->nombres[b], tmpN);
    int t;
    t = g->distancias[a]; g->distancias[a] = g->distancias[b]; g->distancias[b] = t;
    t = g->tiempos[a];    g->tiempos[a]    = g->tiempos[b];    g->tiempos[b]    = t;
    t = g->ids[a];        g->ids[a]        = g->ids[b];        g->ids[b]        = t;
    Color c = g->colores[a]; g->colores[a] = g->colores[b]; g->colores[b] = c;
}

/* Un paso del ordenamiento burbuja. Devuelve true cuando terminó. */
static bool pasoBurbuja(Juego *g) {
    while (g->bi < NUM_CARACOLES - 1 && g->bj >= NUM_CARACOLES - 1 - g->bi) { g->bi++; g->bj = 0; }
    if (g->bi >= NUM_CARACOLES - 1) return true;
    int a = g->bj, b = a + 1;
    g->cmpA = a; g->cmpB = b; g->huboSwap = false;
    if (debeIrAntes(g, b, a)) { intercambiar(g, a, b); g->huboSwap = true; g->swaps++; }
    g->bj++;
    return false;
}

static void imprimirEstado(const Juego *g, int ronda) {
    printf("\n--- Estado de la ronda %d ---\n", ronda);
    for (int i = 0; i < NUM_CARACOLES; i++) printf("%-10s: %d cm\n", g->nombres[i], g->distancias[i]);
}
static void imprimirRanking(const Juego *g) {
    char tb[24];
    printf("\n=== Ranking final (semilla %s) ===\n", g->semillaTxt);
    printf("Posicion  Nombre      Distancia  Tiempo\n");
    for (int i = 0; i < NUM_CARACOLES; i++) {
        fmtTiempo(g->tiempos[i], tb, sizeof tb);
        printf("%-9d %-11s %-3d cm      %s%s\n", i + 1, g->nombres[i], g->distancias[i], tb, i == 0 ? "  (ganador)" : "");
    }
    fflush(stdout);
}

/* ------------------------------------------------------------------ */
/* Estados                                                             */
/* ------------------------------------------------------------------ */
static void ir(Juego *g, Estado e) {
    g->estado = e; g->tEstado = 0;
    switch (e) {
        case ST_MENU: case ST_REGLAS: musica(M_MENU); break;
        case ST_CARRERA: case ST_ORDEN: musica(M_CARRERA); break;
        case ST_PODIO: musica(M_PODIO); g->pod1 = g->pod2 = g->pod3 = false; break;
    }
}

static void iniciarCarrera(Juego *g) {
    crearSemilla(g);
    for (int i = 0; i < NUM_CARACOLES; i++) {
        strcpy(g->nombres[i], NOMBRES_BASE[i]);
        g->colores[i] = COLORES_BASE[i];
        g->distancias[i] = 0; g->tiempos[i] = 0; g->ids[i] = i;
        g->posX[i] = PISTA_X0 + 50; g->mov[i] = 0; g->floatT[i] = 0; g->ultAvance[i] = 0;
        g->cardY[i] = CARD_Y0 + i * CARD_DY;
    }
    g->ronda = 1; g->caracol = 0; g->fase = FASE_TIRO; g->tFase = 0;
    g->ultimoValor = 0; g->ultimoMin = 0;
    g->bi = g->bj = 0; g->cmpA = g->cmpB = -1; g->swaps = 0;
    g->huboSwap = false; g->ordenado = false; g->tPaso = 0; g->tFinOrden = 0;
    memset(g->part, 0, sizeof g->part);
    printf("\nSemilla (fecha/hora del PC): %s  -> %u\n", g->semillaTxt, g->semilla);
    ir(g, ST_CARRERA);
    tocar(S_DADO);
}

static const char *OPCIONES[3] = { "JUGAR", "REGLAS", "SALIR" };
static Rectangle rectOpcion(int i) { return (Rectangle){ ANCHO / 2 - 170, 370 + i * 85, 340, 65 }; }

static void activarOpcion(Juego *g, int i) {
    tocar(S_CLICK);
    if (i == 0) iniciarCarrera(g);
    else if (i == 1) ir(g, ST_REGLAS);
    else g->salir = true;
}

static void actualizarMenu(Juego *g) {
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) { g->menuSel = (g->menuSel + 1) % 3; tocar(S_CLICK); }
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W))   { g->menuSel = (g->menuSel + 2) % 3; tocar(S_CLICK); }
    Vector2 m = GetMousePosition(), d = GetMouseDelta();
    if (d.x != 0 || d.y != 0)
        for (int i = 0; i < 3; i++) if (CheckCollisionPointRec(m, rectOpcion(i))) g->menuSel = i;
    if (IsKeyPressed(KEY_ENTER)) activarOpcion(g, g->menuSel);
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(m, rectOpcion(g->menuSel)))
        activarOpcion(g, g->menuSel);
}

static void actualizarCarrera(Juego *g, float dt) {
    if (IsKeyDown(KEY_SPACE)) dt *= 4.0f;
    g->tFase += dt;
    switch (g->fase) {
    case FASE_TIRO:
        if (g->tFase >= 0.9f) {
            int c = g->caracol;
            int d = 1 + rand() % 10;      /* 1..10 cm  (los duendes) */
            int m = 15 + rand() % 16;     /* 15..30 min           */
            g->distancias[c] += d; g->tiempos[c] += m;
            g->ultimoValor = d; g->ultimoMin = m; g->ultAvance[c] = d;
            g->floatT[c] = 1.2f; g->floatVal[c] = d;
            chispas(g, (Vector2){ g->posX[c] + 40, 195 + c * 70.0f }, 18, g->colores[c], 220);
            tocar(S_REVELA);
            g->fase = FASE_REVELA; g->tFase = 0;
        }
        break;
    case FASE_REVELA:
        if (g->tFase >= 0.6f) {
            g->caracol++;
            if (g->caracol >= NUM_CARACOLES) {
                imprimirEstado(g, g->ronda);
                g->fase = FASE_RONDA; tocar(S_RONDA);
            } else { g->fase = FASE_TIRO; tocar(S_DADO); }
            g->tFase = 0;
        }
        break;
    case FASE_RONDA:
        if (g->tFase >= 1.1f) {
            g->ronda++;
            if (g->ronda > NUM_RONDAS) g->fase = FASE_FIN;
            else { g->caracol = 0; g->fase = FASE_TIRO; tocar(S_DADO); }
            g->tFase = 0;
        }
        break;
    case FASE_FIN:
        if (g->tFase >= 1.6f) { ir(g, ST_ORDEN); }
        break;
    }
    for (int i = 0; i < NUM_CARACOLES; i++) {
        float obj = PISTA_X0 + 50 + (g->distancias[i] / DIST_MAX) * (PISTA_X1 - PISTA_X0 - 120);
        float diff = obj - g->posX[i];
        g->posX[i] += diff * fminf(1.0f, dt * 4.0f);
        g->mov[i] = clamp01(fabsf(diff) / 10.0f);
        if (g->floatT[i] > 0) g->floatT[i] -= dt;
    }
}

static void actualizarOrden(Juego *g, float dt) {
    if (IsKeyDown(KEY_SPACE)) dt *= 4.0f;
    if (!g->ordenado) {
        g->tPaso += dt;
        if (g->tPaso >= 0.6f) {
            g->tPaso = 0;
            int antes = g->swaps;
            if (pasoBurbuja(g)) {
                g->ordenado = true; g->cmpA = g->cmpB = -1; g->tFinOrden = 0;
                tocar(S_RANKING); imprimirRanking(g);
            } else if (g->swaps != antes) tocar(S_SWAP);
            else tocar(S_CLICK);
        }
    } else {
        g->tFinOrden += dt;
        if (g->tFinOrden > 0.4f && (IsKeyPressed(KEY_ENTER) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT)))
            ir(g, ST_PODIO);
    }
    for (int p = 0; p < NUM_CARACOLES; p++) {
        int id = g->ids[p];
        float obj = CARD_Y0 + p * CARD_DY;
        g->cardY[id] += (obj - g->cardY[id]) * fminf(1.0f, dt * 8.0f);
    }
}

static void actualizarPodio(Juego *g) {
    float t = g->tEstado;
    if (t >= 1.0f && !g->pod3) { g->pod3 = true; tocar(S_PODIO); chispas(g, (Vector2){ 840, 600 }, 40, (Color){ 205, 127, 50, 255 }, 300); }
    if (t >= 2.6f && !g->pod2) { g->pod2 = true; tocar(S_PODIO); chispas(g, (Vector2){ 440, 580 }, 50, (Color){ 200, 205, 215, 255 }, 340); }
    if (t >= 4.5f && !g->pod1) { g->pod1 = true; tocar(S_FANFARIA); chispas(g, (Vector2){ 640, 440 }, 140, GOLD, 520); }
    if (g->pod1 && t < 14.0f) confeti(g, 2);
    if (t > 6.5f) {
        if (IsKeyPressed(KEY_ENTER)) { tocar(S_CLICK); ir(g, ST_MENU); }
        if (IsKeyPressed(KEY_R))     { tocar(S_CLICK); iniciarCarrera(g); }
    }
}

/* ------------------------------------------------------------------ */
/* Dibujo de pantallas                                                 */
/* ------------------------------------------------------------------ */
static void dibujarMenu(const Juego *g, float t) {
    fondoBosque(t);
    const char *titulo = "CARRERA DE CARACOLES";
    int sz = 64, total = MeasureText(titulo, sz);
    float x = ANCHO / 2.0f - total / 2.0f;
    for (int i = 0; titulo[i]; i++) {
        char s[2] = { titulo[i], 0 };
        float dy = sinf(t * 3.0f + i * 0.5f) * 8.0f;
        Color c = (i % 2) ? GOLD : (Color){ 255, 240, 170, 255 };
        DrawText(s, (int)x + 3, (int)(110 + dy) + 3, sz, Fade(BLACK, 0.6f));
        DrawText(s, (int)x, (int)(110 + dy), sz, c);
        x += MeasureText(s, sz) + sz / 10.0f * 0.0f;
    }
    textoC("La Gran Carrera del Bosque de Hoja Verde", ANCHO / 2, 200, 28, RAYWHITE);
    textoC("UCM - Talca 2026", ANCHO / 2, 238, 20, Fade(RAYWHITE, 0.6f));

    for (int i = 0; i < 3; i++) {
        Rectangle r = rectOpcion(i);
        bool sel = (i == g->menuSel);
        if (sel) r.x -= 10, r.width += 20, r.y -= 3, r.height += 6;
        DrawRectangleRounded(r, 0.4f, 10, sel ? GOLD : Fade(BLACK, 0.55f));
        textoC(OPCIONES[i], ANCHO / 2, (int)(r.y + r.height / 2 - 16), 32, sel ? (Color){ 40, 30, 10, 255 } : RAYWHITE);
    }

    time_t ahora = time(NULL);
    struct tm *tm = localtime(&ahora);
    char buf[80];
    if (tm) snprintf(buf, sizeof buf, "Semilla de los duendes: %04d-%02d-%02d %02d:%02d:%02d",
                     tm->tm_year + 1900, tm->tm_mon + 1, tm->tm_mday, tm->tm_hour, tm->tm_min, tm->tm_sec);
    else snprintf(buf, sizeof buf, "Semilla de los duendes: (hora no disponible)");
    textoC(buf, ANCHO / 2, ALTO - 90, 20, Fade(RAYWHITE, 0.7f));

    DrawRectangle(0, ALTO - 40, ANCHO, 40, (Color){ 20, 50, 25, 255 });
    for (int k = 0; k < 3; k++) {
        float cx = fmodf(t * (30.0f + k * 15.0f) + k * 450.0f, ANCHO + 200.0f) - 100.0f;
        dibujarCaracol(cx, ALTO - 12, 0.7f, COLORES_BASE[(k * 2) % NUM_CARACOLES], t + k, 1.0f, true);
    }
}

static void dibujarReglas(float t) {
    fondoBosque(t);
    DrawRectangleRounded((Rectangle){ 140, 70, ANCHO - 280, ALTO - 140 }, 0.05f, 10, Fade(BLACK, 0.65f));
    textoSombra("REGLAS DEL COMITÉ DEL BOSQUE", ANCHO / 2, 100, 40, GOLD);
    const char *r[7] = {
        "1. Participan exactamente 5 caracoles.",
        "2. La carrera consta de 5 rondas.",
        "3. Cada ronda, cada caracol avanza de 1 a 10 cm (lo deciden los duendes).",
        "4. Las distancias avanzadas se acumulan.",
        "5. Al final se ordena el ranking de mayor a menor distancia.",
        "6. En caso de empate gana quien demoró menos tiempo.",
        "7. El ranking final es público, en la Pantalla del Gran Roble."
    };
    for (int i = 0; i < 7; i++) DrawText(r[i], 200, 190 + i * 54, 26, RAYWHITE);
    if (fmodf(t, 1.2f) < 0.8f) textoC("ENTER o ESC para volver", ANCHO / 2, ALTO - 120, 22, GOLD);
}

static void dibujarCarrera(const Juego *g, float t) {
    fondoBosque(t);
    char buf[128];
    DrawRectangle(0, 0, ANCHO, 120, Fade(BLACK, 0.45f));

    int rr = g->ronda > NUM_RONDAS ? NUM_RONDAS : g->ronda;
    if (g->fase == FASE_FIN) snprintf(buf, sizeof buf, "¡CARRERA TERMINADA!");
    else if (g->fase == FASE_RONDA) snprintf(buf, sizeof buf, "Fin de la ronda %d", rr);
    else snprintf(buf, sizeof buf, "RONDA %d / %d", rr, NUM_RONDAS);
    DrawText(buf, 30, 16, 40, GOLD);
    if (g->fase == FASE_TIRO || g->fase == FASE_REVELA) {
        snprintf(buf, sizeof buf, "Duende %d lanza para %s", g->caracol + 1, g->nombres[g->caracol]);
        DrawText(buf, 30, 66, 22, RAYWHITE);
    }

    Rectangle dado = { ANCHO / 2 - 60, 18, 120, 84 };
    float sh = (g->fase == FASE_TIRO) ? 3.0f : 0.0f;
    dado.x += azarR(-sh, sh); dado.y += azarR(-sh, sh);
    DrawRectangleRounded(dado, 0.2f, 8, Fade(RAYWHITE, 0.95f));
    char d[8]; Color cd = DARKGRAY;
    if (g->fase == FASE_TIRO) snprintf(d, sizeof d, "%d", (int)(t * 25.0f) % 10 + 1);
    else if (g->fase == FASE_REVELA) { snprintf(d, sizeof d, "%d", g->ultimoValor); cd = DARKGREEN; }
    else snprintf(d, sizeof d, "-");
    textoC(d, (int)(dado.x + dado.width / 2), (int)dado.y + 8, 64, cd);

    snprintf(buf, sizeof buf, "Semilla: %s", g->semillaTxt);
    DrawText(buf, ANCHO - 30 - MeasureText(buf, 18), 20, 18, Fade(RAYWHITE, 0.8f));
    const char *ayuda = "ESPACIO: acelerar  |  ESC: menú";
    DrawText(ayuda, ANCHO - 30 - MeasureText(ayuda, 18), 46, 18, Fade(RAYWHITE, 0.6f));

    for (int i = 0; i < NUM_CARACOLES; i++) {
        float y = 195 + i * 70.0f;
        bool activo = (i == g->caracol) && (g->fase == FASE_TIRO || g->fase == FASE_REVELA);
        Rectangle lane = { PISTA_X0 - 20, y - 30, PISTA_X1 - PISTA_X0 + 40, 62 };
        DrawRectangleRounded(lane, 0.3f, 8, Fade((i % 2) ? (Color){ 70, 105, 55, 255 } : (Color){ 55, 90, 45, 255 }, 0.6f));
        if (activo) DrawRectangleRounded(lane, 0.3f, 8, Fade(GOLD, 0.18f));
        DrawRectangle((int)PISTA_X0, (int)y - 30, 4, 62, RAYWHITE);

        float tr = g->posX[i] - PISTA_X0 - 30;
        if (tr > 0) DrawRectangleRounded((Rectangle){ PISTA_X0 + 10, y + 18, tr, 6 }, 1.0f, 4, Fade(WHITE, 0.22f));

        DrawCircle(34, (int)y, 10, g->colores[i]);
        DrawText(g->nombres[i], 52, (int)y - 12, 24, RAYWHITE);

        float salto = (activo && g->fase == FASE_TIRO) ? fabsf(sinf(t * 14.0f)) * 14.0f : 0.0f;
        dibujarDuende(PISTA_X0 - 45, y + 2, 0.8f, t + i, salto);

        dibujarCaracol(g->posX[i], y + 22, 0.75f, g->colores[i], t + i, g->mov[i], true);

        if (g->floatT[i] > 0) {
            snprintf(buf, sizeof buf, "+%d cm", g->floatVal[i]);
            float up = (1.2f - g->floatT[i]) * 30.0f;
            DrawText(buf, (int)g->posX[i] - 10, (int)(y - 34 - up), 24, Fade(LIME, clamp01(g->floatT[i])));
        }
    }
    /* Meta cuadriculada */
    for (int i = 0; i < NUM_CARACOLES; i++) {
        float y = 195 + i * 70.0f - 30;
        for (int r = 0; r < 8; r++)
            for (int c = 0; c < 2; c++)
                DrawRectangle((int)PISTA_X1 + c * 8, (int)y + r * 8, 8, 8, ((r + c) % 2) ? BLACK : RAYWHITE);
    }

    snprintf(buf, sizeof buf, "--- Estado de la ronda %d ---", rr);
    textoC(buf, ANCHO / 2, 516, 22, GOLD);
    for (int i = 0; i < NUM_CARACOLES; i++) {
        Rectangle r = { 60 + i * 235.0f, 548, 220, 140 };
        DrawRectangleRounded(r, 0.12f, 8, Fade(BLACK, 0.6f));
        DrawRectangleRounded((Rectangle){ r.x, r.y, r.width, 10 }, 1.0f, 4, g->colores[i]);
        DrawText(g->nombres[i], (int)r.x + 16, (int)r.y + 22, 26, RAYWHITE);
        snprintf(buf, sizeof buf, "%d cm", g->distancias[i]);
        DrawText(buf, (int)r.x + 16, (int)r.y + 55, 44, GOLD);
        char tb[24]; fmtTiempo(g->tiempos[i], tb, sizeof tb);
        snprintf(buf, sizeof buf, "+%d cm   %s", g->ultAvance[i], tb);
        DrawText(buf, (int)r.x + 16, (int)r.y + 110, 20, Fade(RAYWHITE, 0.75f));
    }
    dibujarParticulas(g);
}

static void dibujarOrden(const Juego *g, float t) {
    fondoBosque(t);
    DrawRectangle(0, 0, ANCHO, 110, Fade(BLACK, 0.45f));
    textoSombra(g->ordenado ? "RANKING FINAL" : "Ordenando el ranking (burbuja)...", ANCHO / 2, 24, 44, GOLD);
    float x = 190, w = 900, h = 70;
    DrawText("POS", (int)x + 28, 120, 20, Fade(RAYWHITE, 0.8f));
    DrawText("NOMBRE", (int)x + 200, 120, 20, Fade(RAYWHITE, 0.8f));
    DrawText("DISTANCIA", (int)x + 470, 120, 20, Fade(RAYWHITE, 0.8f));
    DrawText("TIEMPO", (int)x + 620, 120, 20, Fade(RAYWHITE, 0.8f));

    char buf[64], tb[24];
    for (int p = 0; p < NUM_CARACOLES; p++) {
        int id = g->ids[p];
        float y = g->cardY[id];
        if (!g->ordenado && (p == g->cmpA || p == g->cmpB))
            DrawRectangleRounded((Rectangle){ x - 6, y - 6, w + 12, h + 12 }, 0.25f, 8,
                                 Fade(g->huboSwap ? LIME : GOLD, 0.55f));
        if (g->ordenado && p == 0)
            DrawRectangleRounded((Rectangle){ x - 5, y - 5, w + 10, h + 10 }, 0.25f, 8, GOLD);
        DrawRectangleRounded((Rectangle){ x, y, w, h }, 0.25f, 8, (Color){ 20, 40, 30, 240 });
        DrawRectangleRounded((Rectangle){ x, y, 14, h }, 0.5f, 4, g->colores[p]);
        snprintf(buf, sizeof buf, "%d", p + 1);
        DrawText(buf, (int)x + 36, (int)y + 14, 44, GOLD);
        dibujarCaracol(x + 130, y + 56, 0.5f, g->colores[p], t, 0, true);
        DrawText(g->nombres[p], (int)x + 200, (int)y + 20, 32, RAYWHITE);
        snprintf(buf, sizeof buf, "%d cm", g->distancias[p]);
        DrawText(buf, (int)x + 470, (int)y + 20, 32, RAYWHITE);
        fmtTiempo(g->tiempos[p], tb, sizeof tb);
        DrawText(tb, (int)x + 620, (int)y + 20, 32, RAYWHITE);
        if (g->ordenado && p == 0) DrawText("(ganador)", (int)x + 770, (int)y + 26, 22, GOLD);
        if (g->ordenado && p == 1) DrawText("(segundo lugar)", (int)x + 770, (int)y + 26, 22, (Color){ 200, 205, 215, 255 });
        if (g->ordenado && p == 2) DrawText("(tercer lugar)", (int)x + 770, (int)y + 26, 22, (Color){ 205, 127, 50, 255 });
    }
    if (!g->ordenado) {
        if (g->cmpA >= 0) snprintf(buf, sizeof buf, "Comparando %s con %s  |  intercambios: %d",
                                   g->nombres[g->cmpA], g->nombres[g->cmpB], g->swaps);
        else snprintf(buf, sizeof buf, "Preparando...");
        textoC(buf, ANCHO / 2, 600, 24, RAYWHITE);
        textoC("ESPACIO: acelerar", ANCHO / 2, 640, 18, Fade(RAYWHITE, 0.6f));
    } else if (fmodf(t, 1.2f) < 0.8f) {
        textoC("ENTER: ir al podio", ANCHO / 2, 620, 28, GOLD);
    }
}

static void dibujarPedestal(const Juego *g, int puesto, float cx, float alto, float t0, float t, Color metal) {
    float p = easeOutBack(clamp01((t - t0) / 0.7f));
    if (p <= 0) return;
    float base = 650, hh = alto * p;
    DrawRectangleGradientV((int)(cx - 95), (int)(base - hh), 190, (int)hh, metal, ColorBrightness(metal, -0.45f));
    DrawRectangle((int)(cx - 95), (int)(base - hh), 190, 8, ColorBrightness(metal, 0.4f));
    char buf[48], tb[24];
    snprintf(buf, sizeof buf, "%d", puesto);
    if (hh > 70) textoC(buf, (int)cx, (int)(base - hh + 12), 60, Fade(BLACK, 0.55f));
    if (t - t0 > 0.5f) {
        int i = puesto - 1;
        bool ganador = (puesto == 1);
        float e = ganador ? 1.3f : 0.95f;
        float brinco = fabsf(sinf((t - t0) * 4.0f)) * (ganador ? 14.0f : 6.0f);
        dibujarCaracol(cx, base - hh + 4 - brinco, e, g->colores[i], t, 0.35f, true);
        float ny = base - hh - e * 78 - 36 - brinco;
        textoSombra(g->nombres[i], (int)cx, (int)ny, ganador ? 40 : 30, RAYWHITE);
        if (ganador) dibujarCorona(cx, ny - 8, 1.1f);
        fmtTiempo(g->tiempos[i], tb, sizeof tb);
        snprintf(buf, sizeof buf, "%d cm - %s", g->distancias[i], tb);
        textoC(buf, (int)cx, (int)(base - 28), 18, Fade(BLACK, 0.7f));
    }
}

static void dibujarPodio(const Juego *g, float t) {
    DrawRectangleGradientV(0, 0, ANCHO, ALTO, (Color){ 15, 10, 40, 255 }, (Color){ 5, 5, 15, 255 });
    float sh = (t > 4.5f) ? fmaxf(0.0f, 1.0f - (t - 4.5f) * 2.5f) * 14.0f : 0.0f;
    Camera2D cam = { 0 };
    cam.zoom = 1.0f;
    cam.offset = (Vector2){ azarR(-sh, sh), azarR(-sh, sh) };
    BeginMode2D(cam);

    float inten = (t > 4.5f) ? fminf(1.0f, t - 4.5f) : 0.0f;
    Vector2 c = { 640, 420 };
    for (int k = 0; k < 14; k++) {
        float a = t * 0.25f + k * 0.4488f, da = 0.2244f;
        Color col = Fade(inten > 0 ? GOLD : SKYBLUE, 0.05f + 0.14f * inten);
        DrawTriangle(c, (Vector2){ c.x + cosf(a + da) * 1400, c.y + sinf(a + da) * 1400 },
                        (Vector2){ c.x + cosf(a) * 1400, c.y + sinf(a) * 1400 }, col);
    }
    textoSombra("PODIO FINAL", ANCHO / 2, 22, 54, RAYWHITE);

    DrawRectangle(0, 650, ANCHO, 70, (Color){ 12, 10, 25, 255 });
    dibujarPedestal(g, 3, 840, 105, 1.0f, t, (Color){ 205, 127, 50, 255 });
    dibujarPedestal(g, 2, 440, 150, 2.6f, t, (Color){ 200, 205, 215, 255 });
    dibujarPedestal(g, 1, 640, 210, 4.5f, t, (Color){ 255, 205, 60, 255 });

    if (t > 0.4f) {
        float a = clamp01((t - 0.4f) / 0.6f);
        char buf[80], tb[24];
        for (int i = 3; i < NUM_CARACOLES; i++) {
            Rectangle r = { 40, 140.0f + (i - 3) * 62.0f, 300, 52 };
            DrawRectangleRounded(r, 0.3f, 8, Fade(BLACK, 0.5f * a));
            fmtTiempo(g->tiempos[i], tb, sizeof tb);
            snprintf(buf, sizeof buf, "%dº %s", i + 1, g->nombres[i]);
            DrawText(buf, (int)r.x + 14, (int)r.y + 6, 22, Fade(RAYWHITE, a));
            snprintf(buf, sizeof buf, "%d cm - %s", g->distancias[i], tb);
            DrawText(buf, (int)r.x + 14, (int)r.y + 30, 16, Fade(RAYWHITE, 0.7f * a));
        }
    }
    if (t > 4.5f) {
        float s = easeOutBack(clamp01((t - 4.5f) / 0.6f)) * (1.0f + 0.04f * sinf(t * 6.0f));
        textoSombra("¡CAMPEÓN!", ANCHO / 2, 85, (int)(78 * s), GOLD);
    }
    EndMode2D();

    dibujarParticulas(g);
    if (t > 4.5f && t < 5.3f) DrawRectangle(0, 0, ANCHO, ALTO, Fade(WHITE, 1.0f - (t - 4.5f) / 0.8f));
    if (t > 6.5f && fmodf(t, 1.2f) < 0.8f)
        textoC("ENTER: menú    |    R: otra carrera (nueva semilla)", ANCHO / 2, 686, 22, GOLD);
}

/* ------------------------------------------------------------------ */
/* main                                                                */
/* ------------------------------------------------------------------ */
static Juego g;

int main(void) {
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(ANCHO, ALTO, "Carrera de Caracoles - Bosque de Hoja Verde");
    InitAudioDevice();
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);
    cargarAudio();

    g.menuSel = 0;
    ir(&g, ST_MENU);

    while (!WindowShouldClose() && !g.salir) {
        float dt = GetFrameTime();
        if (dt > 0.05f) dt = 0.05f;
        float t = (float)GetTime();
        g.tEstado += dt;

        actualizarMusica();
        actualizarParticulas(&g, dt);

        if (IsKeyPressed(KEY_ESCAPE)) {
            if (g.estado == ST_MENU) g.salir = true;
            else ir(&g, ST_MENU);
        }

        switch (g.estado) {
            case ST_MENU:    actualizarMenu(&g); break;
            case ST_REGLAS:  if (IsKeyPressed(KEY_ENTER)) { tocar(S_CLICK); ir(&g, ST_MENU); } break;
            case ST_CARRERA: actualizarCarrera(&g, dt); break;
            case ST_ORDEN:   actualizarOrden(&g, dt); break;
            case ST_PODIO:   actualizarPodio(&g); break;
        }

        BeginDrawing();
        ClearBackground(BLACK);
        switch (g.estado) {
            case ST_MENU:    dibujarMenu(&g, t); break;
            case ST_REGLAS:  dibujarReglas(t); break;
            case ST_CARRERA: dibujarCarrera(&g, t); break;
            case ST_ORDEN:   dibujarOrden(&g, t); break;
            case ST_PODIO:   dibujarPodio(&g, t); break;
        }
        EndDrawing();
    }

    descargarAudio();
    CloseAudioDevice();
    CloseWindow();
    return 0;
}