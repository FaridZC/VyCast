# Arquitectura de VyCast 0.2

## Sesiones móviles

La ventana Home usa Qt Widgets. La navegación, los ajustes locales y la biblioteca se gestionan en src/home.cpp. Los argumentos de proceso se construyen en src/mobile.cpp como listas, sin intérprete de comandos. Solo hay una sesión móvil activa. Las ventanas de reproducción de archivos son independientes.

| Ruta | Detección | Imagen, control y grabación |
| --- | --- | --- |
| Android por USB | ADB selecciona un dispositivo físico con -d. Tras pedir autorización, las consultas usan su número de serie en memoria. | scrcpy recibe H.264 y abre una ventana SDL con control opcional. El perfil ajusta el límite del lado largo en función de wm size. El indicador de 1080p es un objetivo. La grabación MKV se decide al arrancar. |
| iPhone/iPad por AirPlay | UxPlay con mDNS integrado, iniciado manualmente, PIN aleatorio por sesión. | GStreamer con Direct3D 11 y WASAPI. La solicitud predeterminada es 1920 × 1080 a 60 FPS. Puede escribir MP4 en el PC. Para finalizar hay que detener primero la duplicación en el emisor. |

La ventana principal no recibe los píxeles de los procesos externos. No se aplican los atajos del reproductor a las ventanas móviles. Los ajustes se guardan en QSettings. Los comandos de transferencia trabajan sobre Download y requieren depuración USB autorizada. No se guarda la salida de ADB ni el PIN en el repositorio.

El empaquetado usa directorios separados android y airplay. La compilación de UxPlay se fija por commit. El ZIP oficial de scrcpy se comprueba por SHA-256. Las pruebas de perfiles verifican resolución, proporción, FPS, opciones de control, audio, PIN y grabación. En Windows se ejecutan las herramientas empaquetadas para comprobar su carga y se inspeccionan los complementos de GStreamer. Estas pruebas no cubren la negociación con un teléfono físico.

## Reproductor local y banco de pruebas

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

## Límites del reproductor local

- Decodificación y conversión por CPU. Escritura y decodificación comparten hilo. Un disco lento puede retrasar la vista previa. La interfaz puede descartar imágenes sin que se pierdan los paquetes correspondientes en la grabación.
- Audio de monitorización básico, sin corrección de deriva. Formato de prueba H.264 sin B-frames y AAC, con resolución y parámetros de audio constantes. Sin gestión de rotación de iOS.
- El botón de grabación se procesa al recibir paquetes. Si el emisor se detiene sin cerrar TCP, usa **Detener** para cancelar la sesión. Una nueva conexión requiere volver a pulsar **Escuchar**.
- La interfaz TCP solo sirve para el banco de pruebas. No se debe publicar el puerto, reenviarlo ni usarlo con datos no confiables. No se usa para AirPlay ni para ADB.
- Se puede grabar un flujo ya recibido sin pedir otra codificación al emisor. El coste de capturar y transmitir en un dispositivo físico aún no se ha medido.

## Validación

Ejecuta `python tests/smoke.py RUTA_AL_EJECUTABLE` con Qt, FFmpeg y sus bibliotecas disponibles. El script genera dos segundos a 1920 × 1080 y 60 FPS, prueba archivo y TCP, compara hashes de paquetes y marcas de tiempo con ffprobe, comprueba la firma PNG y rechaza una entrada inválida. Requiere el puerto local 47832 libre.

Prueba manual adicional: arranca la demo, graba durante varios segundos, cambia el tamaño de la ventana, silencia el audio, guarda un PNG y detén la grabación. Comprueba en otro reproductor que el MKV conserva su resolución y su pista de audio. Repite minimizando la ventana y cancelando una escucha sin emisor.
