# VyCast 0.3.2 · Windows x64

Duplica un Android por USB o un iPhone/iPad por AirPlay. Graba la sesión en el PC. El inicio permite elegir el dispositivo, abrir grabaciones y configurar la calidad. El visor experimental integra el receptor en Pantalla. Si la imagen o el teclado fallan, desactiva **Integrar la duplicación** en Configuración y vuelve a conectar.

**Versión de prueba.** La integración necesita validación en dispositivos físicos. La demo es 1920 × 1080 a 60 FPS. La resolución y la frecuencia reales del móvil dependen de su pantalla, codificador, contenido, red y PC. La app no genera fotogramas artificiales.

![Vista de inicio de VyCast 0.3 en modo oscuro](docs/inicio-03.png)

## 0.3.1 · Panel Gamer y control Android

Pulsa **Gamer** en Pantalla o **Ctrl+G** con el foco en VyCast para mostrar las métricas a la izquierda sin cambiar la calidad. El perfil Gaming lo activa al conectar. Los FPS corresponden a fotogramas mostrados por scrcpy, no al contador interno del juego. El panel separa el objetivo y los datos observados. El guion indica falta de datos. La temperatura es la de la batería. En modo flotante se oculta el panel.

[Ver el panel Gamer en una prueba de interfaz con métricas simuladas](docs/gamer-031.png)

### Si tu Redmi muestra imagen pero no responde

1. Comprueba **Configuración → Controlar Android con teclado y ratón**. En Android usa primero **Estándar · SDK**.
2. En algunas versiones de MIUI existe **Depuración USB (Ajustes de seguridad)** además de la depuración normal. Permite simular entradas desde un PC autorizado. Si decides conceder ese permiso en tu equipo de confianza, reinicia el móvil tras activarlo. Desactívalo cuando ya no lo necesites. [Guía de scrcpy](https://github.com/Genymobile/scrcpy/blob/v5.1/FAQ.md#mouse-and-keyboard-do-not-work).
3. También puedes finalizar la sesión y elegir **Teclado y ratón físicos · UHID** en Android antes de duplicar. Requiere compatibilidad del sistema. Alt izquierdo libera el puntero. Si falla, vuelve a Estándar.
4. Desactiva temporalmente la integración de ventanas y repite la prueba para distinguir un fallo de foco de un permiso del móvil. No hace falta modificar un teléfono que ya funciona.

## Novedades de la prueba 0.3

- **Pantalla** muestra el receptor móvil dentro de VyCast mediante Win32. Si Windows impide la integración se conserva la ventana externa. Usa el botón F11 o Flotante y vuelve con Esc o el mismo botón. La captura corresponde al área visible del visor, puede incluir oclusiones y depende del controlador de vídeo.
- **Configuración** permite elegir tema, perfil y control de Android. El portapapeles automático y el apagado de la pantalla física son opcionales y requieren control habilitado. Ctrl+B contrae el menú. Los perfiles Gaming y Ultra solicitan hasta 120 FPS y pueden exceder la capacidad del equipo.
- **Galería** agrupa los archivos multimedia del PC. **Archivos** transfiere documentos. **Herramientas** comprueba si están los ejecutables y abre las descargas de GitHub.
- Para Android 11 o superior por Wi-Fi, activa Depuración inalámbrica en una red privada. Pulsa Emparejar Wi-Fi y usa la dirección IPv4, el puerto de vinculación y el código del teléfono. Después pulsa Conectar Wi-Fi con el puerto que aparece en la pantalla principal de depuración inalámbrica. Desactiva la depuración y elimina el emparejamiento desde Android cuando ya no lo necesites.
- La integración depende de las ventanas de scrcpy y UxPlay. Al iniciar o rotar puede verse brevemente una ventana separada. Comprueba primero una sesión corta. Las estadísticas aparecen solo si el receptor las comunica.

## Seguimiento

[Ver tareas completadas, prioridades de 0.3 y pruebas pendientes](ROADMAP.md)

## Instalar

1. [Descarga la última prueba de VyCast para Windows x64](https://github.com/FaridZC/VyCast/releases/download/preview/VyCast-Windows-x64.zip). Es un enlace público y se mantiene entre compilaciones.
2. Extrae todo el ZIP en una carpeta nueva y abre **VyCast.exe**. Conserva las carpetas android y airplay junto al ejecutable. El programa aún no lleva firma digital.
3. Para comprobar imagen, sonido y grabación sin un móvil, pulsa **Ver demo**. En el reproductor, Ctrl+R inicia o termina un MKV, Ctrl+S guarda un PNG, F11 alterna pantalla completa. Los atajos corresponden al reproductor de escritorio.

## Android · USB

1. Activa las opciones de desarrollador (siete toques en Número de compilación) y **Depuración USB**. Conecta un solo Android con un cable de datos. Desbloquéalo.
2. Elige **Android** en VyCast. Comprueba que reconoces el PC antes de aceptar el aviso de autorización del teléfono. Pulsa **Volver a buscar** si hace falta.
3. Marca la opción de grabar si quieres un MKV y pulsa **Duplicar pantalla**. Para terminar, cierra la ventana de Android. Usa el teclado y el ratón en esa ventana. El audio requiere Android 11 o posterior y puede estar restringido por la app.
4. En **Archivos**, envía un archivo a Download o elige un archivo de esa carpeta para copiarlo al PC. Los envíos reciben un prefijo único para evitar sobrescrituras. Con el control activo también puedes soltar archivos sobre la ventana de scrcpy (los APK se tratan como instalaciones, solo usa software de confianza).
5. Cuando termines, desactiva la depuración USB si ya no la necesitas. ADB da al PC autorizado acceso amplio al teléfono.

Si Windows no detecta el móvil, prueba otro cable, el modo de transferencia de archivos y el [controlador del fabricante](https://developer.android.com/studio/run/oem-usb). Si el móvil rechaza el formato, prueba 720p, 30 FPS y sin audio en Configuración. Algunos fabricantes limitan la inyección de eventos.

## iPhone y iPad · AirPlay

1. Conecta el PC y el dispositivo a la misma red privada de confianza. Elige **iPhone o iPad**, marca la grabación si quieres MP4 y pulsa **Activar AirPlay**.
2. Si Windows solicita acceso a la red para uxplay.exe, permite solo redes privadas. No desactives el firewall. La detección utiliza mDNS. Evita VPN, redes de invitados o puntos de acceso con aislamiento entre clientes.
3. Abre **Centro de control → Duplicar pantalla → VyCast**. Introduce el código que aparece en el PC si se solicita. No compartas ese código.
4. Para finalizar el archivo, primero pulsa **Detener duplicación** en iOS. Después pulsa **Desactivar AirPlay** en VyCast. Mientras el receptor esté activo puede aceptar más conexiones.

Si usabas la versión anterior, extrae todo el ZIP nuevo, incluida la carpeta **airplay**. La versión 0.3.2 reemplaza el receptor que podía cerrarse con el error 0xc000001d en algunos procesadores.

Ante un fallo de inicio, salvo si falta el ejecutable o Windows indica una instrucción de CPU incompatible, VyCast reintenta una vez durante los primeros 15 segundos con el mismo PIN, vídeo por CPU y sin audio. Puedes elegir **Modo compatible** antes de iniciar. El reintento se omite al grabar, al recibir una solicitud o al desactivar el receptor. Si persiste, comparte solo el mensaje y el código de error de la pantalla de AirPlay. Guarda el PIN en privado.

Esta vía usa el emisor AirPlay del sistema. No instala nada en iOS. No ofrece USB, control remoto ni exploración de archivos de iOS. El contenido protegido puede verse en negro. Para la salida de vídeo se necesita Direct3D 11 y para el sonido un dispositivo de audio de Windows.

## Grabaciones y calidad

La grabación de un móvil se elige **antes** de conectar y dura toda la sesión. Se guardan los paquetes recibidos sin pedir una segunda codificación al móvil. El teléfono consume recursos al capturar y transmitir. Cerrar un proceso a la fuerza o quedarse sin espacio puede dañar un archivo.

Los resultados aparecen en **Galería** y en Vídeos/VyCast. En **Configuración** puedes cambiar la carpeta y elegir 1080p o 720p, 60 o 30 FPS, audio, control y tasa de bits de Android. Los cambios se aplican al abrir una sesión nueva. AirPlay recibe una solicitud de resolución y FPS. Android conserva la proporción y usa como objetivo el lado corto de la pantalla, por ejemplo 1080 × 2400. La imagen estática puede producir pocos cuadros por segundo.

## Publicación de pruebas

Tras compilar y superar las pruebas de Windows en `main`, GitHub Actions actualiza una única [versión preliminar](https://github.com/FaridZC/VyCast/releases/tag/preview). Su descripción incluye la compilación, el commit y la suma SHA-256 del ZIP. Las solicitudes de cambios y las ramas de trabajo solo generan artefactos de Actions. Las versiones estables se publican aparte.

## Desarrollo

Rust estable MSVC (rustc en PATH), C++20, Visual Studio 2022 x64, CMake 3.24+, Qt 6.8 Widgets, Network y Multimedia, FFmpeg compartido. Para compilar el programa con Qt en PATH:

```powershell
cmake -S . -B build -DFFMPEG_ROOT=C:/ffmpeg -DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/msvc2022_64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

La distribución completa se genera con [.github/workflows/windows.yml](.github/workflows/windows.yml). Primero ejecuta tools/airplay.sh en MSYS2 UCRT64 con los paquetes enumerados allí. Después ejecuta build-windows.ps1 en PowerShell 7 con Qt, ffmpeg con libx264, ffprobe y Python 3 en PATH. Usa una carpeta de compilación limpia.

Consulta [arquitectura y pruebas](ARCHITECTURE.md), [componentes externos](THIRD_PARTY.md) y [próximos hitos](ROADMAP.md).
