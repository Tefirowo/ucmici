/*
 * assets.h - Localiza la carpeta "assets" y arma rutas.
 *
 * Orden de busqueda de la raiz (se usa la primera que exista):
 *   1. variable de entorno CARACOL_ASSETS
 *   2. ./assets   3. ../assets   4. ../../assets
 *   5. <carpeta del ejecutable>/assets   6. <carpeta del ejecutable>/../assets
 * Asi el juego funciona lanzado desde la raiz del proyecto, desde build/
 * o desde Visual Studio / VS Code sin configurar nada.
 *
 * Si un archivo no existe NO es un error: quien lo pide usa un placeholder.
 */
#ifndef CORE_ASSETS_H
#define CORE_ASSETS_H

const char *assets_root(void);
/* Ruta completa "<raiz>/<relativa formateada>". Buffer rotativo (8 usos). */
const char *assets_path(const char *fmt, ...);
int         assets_file_exists(const char *fmt, ...);
int         assets_dir_exists(const char *fmt, ...);

#endif
