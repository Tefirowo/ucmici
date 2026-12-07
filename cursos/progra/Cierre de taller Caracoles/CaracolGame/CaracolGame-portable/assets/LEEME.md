# Carpeta de arte (assets)

Todo el arte es PNG con transparencia, **hasta 512x512 px**. Si falta un archivo el juego usa un
placeholder y no se cierra. Guía completa: `docs/GUIA_ARTE.md`.

```
assets/
  caracoles/
    test/normal_0.png                 <- prueba rápida: sirve para TODOS los caracoles sin arte propio
    Turbo|Rayo|Chispa|Bombon|Relampago/
      frente|derecha|atras/           <- "izquierda" no existe: es "derecha" espejada
        normal_0.png, normal_1.png ... esfuerzo_0.png ... cansado_0.png ...
  duendes/
    gradas/variante_1/ ...            <- mirando, espectante, depie, ap1, ap2  (.png)
    carrera/variante_1/ ...           <- calculando, tirando, feliz, triste    (.png)
  sonidos/
    LEEME.md                           <- catálogo de WAV y duraciones sugeridas
    musica_menu.wav, musica_presentacion.wav, ...
```

Torso de los duendes: color exacto **#ff00ff** (el juego lo reemplaza). Los colores de los caracoles
van dibujados y NO se cambian.

Los sonidos son opcionales; deben ser WAV y guardarse directamente en `assets/sonidos/`. La lista
completa de nombres, uso y duración recomendada está en `assets/sonidos/LEEME.md`.
