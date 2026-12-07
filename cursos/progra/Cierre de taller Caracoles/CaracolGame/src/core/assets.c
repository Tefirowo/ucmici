#include "core/assets.h"
#include "raylib.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

#define ASSETS_BUF 1024
#define ASSETS_RING 8
#define ASSETS_OUT 1100

static char g_root[512];
static int  g_root_ready = 0;

static int try_root(const char *cand)
{
    if (cand != NULL && cand[0] != '\0' && DirectoryExists(cand)) {
        snprintf(g_root, sizeof g_root, "%s", cand);
        return 1;
    }
    return 0;
}

const char *assets_root(void)
{
    char tmp[400];
    const char *app;
    if (g_root_ready) return g_root;
    g_root_ready = 1;

    if (try_root(getenv("CARACOL_ASSETS"))) goto found;
    if (try_root("assets"))                 goto found;
    if (try_root("../assets"))              goto found;
    if (try_root("../../assets"))           goto found;
    app = GetApplicationDirectory();
    snprintf(tmp, sizeof tmp, "%sassets", app);
    if (try_root(tmp))                      goto found;
    snprintf(tmp, sizeof tmp, "%s../assets", app);
    if (try_root(tmp))                      goto found;

    snprintf(g_root, sizeof g_root, "assets");
    TraceLog(LOG_WARNING, "ASSETS: no se encontro la carpeta 'assets'; se usaran placeholders");
    return g_root;
found:
    TraceLog(LOG_INFO, "ASSETS: raiz = %s", g_root);
    return g_root;
}

const char *assets_path(const char *fmt, ...)
{
    static char ring[ASSETS_RING][ASSETS_OUT];
    static int  idx = 0;
    char rel[512];
    va_list ap;
    char *out = ring[idx];
    idx = (idx + 1) % ASSETS_RING;

    va_start(ap, fmt);
    vsnprintf(rel, sizeof rel, fmt, ap);
    va_end(ap);
    snprintf(out, ASSETS_OUT, "%s/%s", assets_root(), rel);
    return out;
}

int assets_file_exists(const char *fmt, ...)
{
    char rel[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(rel, sizeof rel, fmt, ap);
    va_end(ap);
    return FileExists(assets_path("%s", rel)) ? 1 : 0;
}

int assets_dir_exists(const char *fmt, ...)
{
    char rel[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(rel, sizeof rel, fmt, ap);
    va_end(ap);
    return DirectoryExists(assets_path("%s", rel)) ? 1 : 0;
}
