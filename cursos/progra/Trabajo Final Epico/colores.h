/* colores.h - codigos ANSI para colorear la salida 
   Casi totalmente inecesario, motivos únicamente visuales xd*/
#ifndef COLORES_H
#define COLORES_H

#ifdef SIN_COLOR              /* compilar con -DSIN_COLOR para desactivar */
  #define C_RESET    ""
  #define C_NEGRITA  ""
  #define C_ROJO     ""
  #define C_VERDE    ""
  #define C_AMARILLO ""
  #define C_AZUL     ""
  #define C_MAGENTA  ""
  #define C_CYAN     ""
#else
  #define C_RESET    "\033[0m"   /* siempre cerrar con esto */
  #define C_NEGRITA  "\033[1m"
  #define C_ROJO     "\033[31m"
  #define C_VERDE    "\033[32m"
  #define C_AMARILLO "\033[33m"
  #define C_AZUL     "\033[34m"
  #define C_MAGENTA  "\033[35m"
  #define C_CYAN     "\033[36m"
#endif

#endif