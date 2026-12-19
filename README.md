# VyCast

Receptor de escritorio para Windows 10/11 x64. El objetivo es visualizar la pantalla de un iPhone o iPad y grabar en el PC los mismos paquetes que llegan para la vista previa.

**Prototipo 0.1** · La fuente de prueba es un vídeo local o una transmisión Matroska por TCP en el mismo PC. Todavía no hay conexión directa a iOS, AirPlay, USB ni control remoto. Los 60 FPS de la señal de prueba no garantizan ese rendimiento en un dispositivo real.

## Probar en Windows

1. Descarga el artefacto **VyCast-Windows-x64** de una compilación correcta en [Actions](https://github.com/FaridZC/VyCast/actions). Descomprime la carpeta completa y abre `VyCast.exe`.
2. Pulsa **Demo**. Verás un patrón de movimiento con tono de prueba. También puedes abrir tu propio MKV con vídeo H.264 y audio AAC opcional.
3. Pulsa **Grabar** (Ctrl+R), espera unos segundos y vuelve a pulsarlo. El archivo MKV empieza en el siguiente fotograma clave. **Captura** (Ctrl+S) guarda el fotograma original en PNG. **Carpeta** abre el directorio de resultados en Vídeos/VyCast.
4. Usa F11 para entrar o salir de pantalla completa. El botón de silencio solo afecta a la escucha local.

Para probar el receptor en directo, pulsa **Escuchar** y ejecuta en el mismo PC con FFmpeg instalado:

```sh
ffmpeg -re -stream_loop -1 -i demo.mkv -c copy -cluster_time_limit 100 -f matroska tcp://127.0.0.1:47832
```

Se acepta una conexión local por sesión. Solo usa fuentes de confianza. El puerto está limitado al equipo local y no hay autenticación. Detén la sesión antes de cambiar de fuente.

## Desarrollo

C++20, CMake 3.24+, Qt 6.8 (Widgets y Multimedia), FFmpeg compartido con cabeceras e import libraries. En una consola de desarrollador de Visual Studio 2022 x64 con Qt en PATH:

```powershell
cmake -S . -B build -DFFMPEG_ROOT=C:/ffmpeg -DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/msvc2022_64
cmake --build build --config Release
```

Coloca los DLL de FFmpeg en PATH. El flujo de Windows describe cómo generar la demo, probar y empaquetar. Para las pruebas se necesitan Python 3, ffprobe y ffmpeg con libx264. Consulta [la arquitectura](ARCHITECTURE.md) y [los próximos hitos](ROADMAP.md).
