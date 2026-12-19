# Componentes externos

La distribución para Windows contiene componentes independientes con sus propias licencias. El código de VyCast inicia los receptores móviles como procesos separados.

- [scrcpy 5.1](https://github.com/Genymobile/scrcpy/tree/v5.1), Genymobile y colaboradores, Apache-2.0. Se utiliza la distribución oficial x64 con ADB, SDL, FFmpeg y demás bibliotecas incluidas por el proyecto. La licencia de scrcpy se copia a android/LICENSE.txt. [Componentes de la distribución](https://github.com/Genymobile/scrcpy/tree/v5.1/release).
- [UxPlay](https://github.com/FDH2/UxPlay/tree/0555e0e3a8e910443940a5be53c42fcaa813341c), GPL-3.0, compilado sin modificar. La distribución incluye el archivo fuente exacto y la licencia en airplay. El script tools/airplay.sh y el flujo de Windows indican cómo reconstruirlo. Los paquetes de MSYS2 se enumeran en airplay/versions.txt, con sus avisos en airplay/licenses. [Recetas y fuentes MSYS2](https://github.com/msys2/MINGW-packages) y [paquetes y fuentes](https://repo.msys2.org/mingw/sources/).
- [GStreamer](https://gstreamer.freedesktop.org/src/) y sus complementos para la reproducción y grabación en UxPlay.
- [Qt 6.8.3](https://download.qt.io/archive/qt/6.8/6.8.3/single/), bibliotecas compartidas bajo LGPLv3. [Licencia de Qt](https://www.qt.io/licensing/open-source-lgpl-obligations).
- [FFmpeg](https://ffmpeg.org/) compartido, distribución win64-lgpl-shared de [FFmpeg-Builds](https://github.com/FFmpeg-Builds/FFmpeg-Builds). [Fuentes](https://github.com/FFmpeg/FFmpeg), [información de licencia](https://ffmpeg.org/legal.html). La generación de la demo utiliza por separado la herramienta de compilación con libx264.

Las marcas Android, Apple, iPhone, iPad y AirPlay son propiedad de sus respectivos titulares. VyCast es un proyecto independiente.
