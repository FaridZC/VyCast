# Cambios

## 0.3.2 · Arranque de AirPlay

- Corrige el cierre 0xc000001d al compilar UxPlay para x64 genérico y bloquear opciones nativas de la máquina de compilación.
- Aísla GStreamer de otras instalaciones y separa la caché por versión.
- Añade un modo compatible sin audio, un reintento limitado por Rust y mensajes al cerrarse el receptor.
- Comprueba el arranque desde VyCast en Windows. Reduce el tamaño de la demo 1080p60 y omite dos bibliotecas de FFmpeg sin uso.

## 0.3.1 · Modo Gamer y control de Android

- Panel de métricas a la izquierda con Ctrl+G, independiente del perfil de calidad.
- Selección de entrada estándar o UHID y mensajes de ayuda para MIUI.
- Perfiles, cálculo de carga y lectura de FPS en el núcleo Rust.

## 0.3.0 · Visor integrado experimental

- Nueva navegación, temas y perfiles con cálculo de dimensiones y bitrate en Rust.
- Visor Win32, pantalla completa, ventana flotante y capturas del área visible.
- Android inalámbrico, estadísticas y opciones de pantalla física y portapapeles.
- Galería separada y enlaces de descarga en Herramientas.

## 0.2.0 · Prueba de dispositivos

- Nueva pantalla de inicio con Conexión, Archivos y Configuración.
- Android por USB con scrcpy, autorización ADB, control opcional, grabación MKV y transferencias en Descargas.
- iPhone y iPad por AirPlay con UxPlay, código de sesión y grabación MP4 opcional.
- Demo y pruebas multimedia a 1920 × 1080 y 60 FPS. Perfiles de conexión persistentes.

## 0.1.0 · Prototipo de escritorio

- Reproducción de MKV y recepción TCP en el mismo PC.
- Grabación de paquetes originales, captura PNG, control de volumen y vista a pantalla completa.
- Compilación de Windows con demo de 720p60 y pruebas de integración.
