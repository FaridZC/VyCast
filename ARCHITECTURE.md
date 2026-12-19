# Arquitectura de VyCast 0.1

## Flujo de datos

```text
MKV local o TCP 127.0.0.1:47832 (Matroska)
          │
          └─ libavformat · lectura en un hilo de trabajo
                 ├─ paquetes comprimidos → muxer Matroska → disco del PC
                 ├─ vídeo → libavcodec → swscale → último QImage → ventana y PNG
                 └─ audio → libavcodec → swresample → PCM 48 kHz estéreo → QAudioSink
```

La interfaz en Qt Widgets controla una sesión a la vez. El lector reproduce los archivos al ritmo de sus marcas de tiempo y consume TCP al ritmo del emisor. La vista previa recoge la última imagen disponible. Su contador mide entregas a la interfaz, no presentaciones físicas del monitor ni latencia de extremo a extremo. El audio pendiente se limita a 250 ms. Al silenciar se cambia el volumen de salida, sin tocar los paquetes grabados.

Al iniciar la grabación, se espera al siguiente fotograma clave. El muxer copia los parámetros de códec y ajusta las marcas de tiempo de ambas pistas respecto del mismo origen. Puede faltar el audio anterior a ese primer fotograma. Al detener la sesión se cierra el contenedor. Los ficheros se escriben en la carpeta Vídeos/VyCast del usuario.

## Límites de esta versión

- Decodificación y conversión por CPU. Escritura y decodificación comparten hilo. Un disco lento puede retrasar la vista previa. La interfaz puede descartar imágenes sin que se pierdan los paquetes correspondientes en la grabación.
- Audio de monitorización básico, sin corrección de deriva. Formato de prueba H.264 sin B-frames y AAC, con resolución y parámetros de audio constantes. Sin gestión de rotación de iOS.
- El botón de grabación se procesa al recibir paquetes. Si el emisor se detiene sin cerrar TCP, usa **Detener** para cancelar la sesión. Una nueva conexión requiere volver a pulsar **Escuchar**.
- La interfaz TCP solo sirve para el banco de pruebas. No se debe publicar el puerto, reenviarlo ni usarlo con datos no confiables. Un emisor iOS necesitará emparejamiento y transporte seguro.
- Se puede grabar un flujo ya recibido sin pedir otra codificación al emisor. El coste de capturar y transmitir en un dispositivo físico aún no se ha medido.

## Validación

Ejecuta `python tests/smoke.py RUTA_AL_EJECUTABLE` con Qt, FFmpeg y sus bibliotecas disponibles. El script genera dos segundos a 60 FPS, prueba archivo y TCP, compara hashes de paquetes y marcas de tiempo con ffprobe, comprueba la firma PNG y rechaza una entrada inválida. Requiere el puerto local 47832 libre.

Prueba manual adicional: arranca la demo, graba durante varios segundos, cambia el tamaño de la ventana, silencia el audio, guarda un PNG y detén la grabación. Comprueba en otro reproductor que el MKV conserva su resolución y su pista de audio. Repite minimizando la ventana y cancelando una escucha sin emisor.
