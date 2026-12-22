# VyCast · Seguimiento del proyecto

**Versión actual 0.3.2 en pruebas · Windows x64**  |  [Descargar prueba](https://github.com/FaridZC/VyCast/releases/tag/preview)  |  [Historial de cambios](CHANGELOG.md)

[Estado actual](#estado-actual) · [Prioridades de 0.3](#prioridades-de-03) · [Catálogo de funciones](#catálogo-de-funciones) · [Rendimiento](#rendimiento) · [Pruebas](#pruebas) · [Bitácora](#bitácora)

Una casilla marcada indica que el trabajo descrito está hecho. Las pruebas con dispositivos físicos tienen sus propias casillas. **En curso** indica trabajo iniciado y **Por validar** indica que falta una comprobación. Las demás casillas abiertas son propuestas pendientes. Las prioridades son un resumen del catálogo y no se suman dos veces.

## Estado actual

### 0.1 · Receptor de laboratorio
- [x] Vista previa, audio local, captura PNG y grabación MKV sin recodificar.
- [x] Entrada desde archivo o flujo Matroska TCP local.
- [x] Prueba automatizada con H.264 y AAC y flujo de compilación para Windows.

### 0.2 · Primera integración de móviles
- [x] Inicio, perfiles, carpeta configurable y biblioteca de capturas y grabaciones.
- [x] Iniciar scrcpy con el Android autorizado por USB y transferir archivos de Descargas mediante ADB.
- [x] Empaquetar UxPlay con mDNS integrado, código de acceso y grabación MP4 para AirPlay.
- [x] Validar el reproductor local a 1080p60 y los perfiles de conexión.
- [x] Duplicar Android por USB en una ventana externa. El usuario confirmó la imagen en un teléfono real.
- [x] Ofrecer grabación al iniciar una sesión móvil, en MKV para Android y MP4 para AirPlay. Falta validar ambos archivos en hardware.
- [x] Publicar automáticamente en GitHub Releases un ZIP de prueba verificado con enlace permanente.
- [x] Preparar y revisar las maquetas oscuras para teléfono vertical y horizontal. Primera adaptación en 0.3.

### 0.3.1 · Control y panel Gamer

- [x] Registrar pruebas del usuario en 0.3. El Huawei P Smart 2018 acepta control. El Redmi Note 8 de 2019 solo mostró imagen.
- [x] Conservar SDK por defecto e incluir una opción UHID y ayuda sobre MIUI sin cambiar permisos automáticamente.
- [x] Activar el panel izquierdo con el perfil Gaming o con Ctrl+G. Mostrar FPS, resolución, carga, temperatura de batería y tipo de conexión cuando estén disponibles.
- [x] Verificar perfiles, cálculo de carga y lectura de muestras en Rust. Probar el visor con datos simulados.
- [ ] Confirmar botones, teclado y liberación del puntero en el Redmi con SDK y UHID. Comprobar el Huawei de nuevo y contrastar las lecturas con el dispositivo.

### 0.3.2 · AirPlay y tamaño del paquete

- [x] Corregir el cierre 0xc000001d de UxPlay por instrucciones de CPU y verificar el arranque desde VyCast en Windows.
- [x] Agregar diagnóstico visible, modo compatible y un reintento controlado por Rust.
- [x] Reducir el ZIP de 212,7 a 168,3 MiB manteniendo la demo a 1920 × 1080 y 60 FPS.
- [ ] Validar la duplicación con iPhone físico en el equipo donde se comunicó el cierre.

## Prioridades de 0.3

El objetivo inmediato es ver el móvil dentro de VyCast, con el panel de control a la izquierda. La lista ordena el trabajo propuesto. Cada entrega puede cubrir solo una parte.

- [ ] P01 · Migrar el núcleo propio a Rust por etapas, conservando la versión funcional de C++ durante la transición. **En curso.** Rust decide cuándo reintentar AirPlay, calcula el lado largo, los perfiles de calidad, el porcentaje de carga y valida la temperatura y los FPS. La interfaz y el receptor siguen en C++.
- [x] P02 · Implementar la nueva interfaz minimalista de seis secciones.
- [x] P03 · Incorporar tema oscuro, claro y automático.
- [ ] P04 · Integrar la duplicación en la ventana principal, con adaptación vertical y horizontal. **En curso.** Visor Win32 con alternativa externa. Falta validar giro, foco y cierre en dispositivos físicos.
- [x] P05 · Contraer y expandir la barra lateral.
- [ ] P06 · Mostrar controles flotantes que se oculten al dejar de usarlos. **En curso.** La barra inferior se oculta por inactividad. Falta superponerla sin cambiar el área de vídeo.
- [ ] P07 · Iniciar y detener la grabación del móvil sin reconectar. **En curso.** Dos segmentos en una sesión local verificados mediante tests/recording.cpp. El móvil todavía requiere activar la grabación antes de duplicar.
- [ ] P08 · Ofrecer pantalla completa y ventana flotante para el móvil. **En curso.** Controles implementados. Verificar cambio de modo con el foco en el móvil.
- [x] P09 · Apagar solo la pantalla física de Android durante la duplicación.
- [ ] P10 · Mostrar batería, resolución y FPS medidos, separados del perfil solicitado. **En curso.** Panel Gamer lateral con datos de ADB y scrcpy independientes del objetivo. Pendiente verificar valores reales y compatibilidad AirPlay.
- [x] P11 · Compartir el portapapeles con permiso del usuario.
- [x] P12 · Emparejar y duplicar Android por Wi-Fi.
- [x] P13 · Añadir perfiles de rendimiento y calidad.
- [ ] P14 · Instalar componentes opcionales por separado. **En curso.** Herramientas detecta los ejecutables. Falta instalación y retirada independiente.
- [ ] P15 · Buscar e instalar actualizaciones desde Releases dentro de la app. **En curso.** Acceso a versiones y ZIP desde Herramientas. Faltan comparación automática e instalación.

### Verificación de la primera entrega

- [x] [Windows y publicación de prueba](https://github.com/FaridZC/VyCast/actions/runs/50991729822). Núcleo Rust, perfiles, visor Win32 con ventana de prueba, grabación 1080p60 local y TCP, y ZIP verificado.
- [x] Dos segmentos en una sesión local con tests/recording.cpp en Linux.

- [x] Compilar y probar las funciones Rust con casos de orientación y perfiles.
- [x] Recorrer la interfaz de escritorio en Linux con receptores simulados.
- [ ] Validar en teléfonos físicos el visor, el cambio de orientación, la entrada, el portapapeles con consentimiento, el ahorro de pantalla y el emparejamiento inalámbrico.
- [ ] Comparar el consumo con los 48,7 MB de referencia e identificar problemas de escalado de Windows.

## Catálogo de funciones

### Navegación y apariencia

| Sección prevista | Funciones principales |
| --- | --- |
| Conexión | Dispositivos, USB, Wi-Fi, emparejamiento y diagnóstico |
| Pantalla | Duplicación integrada, controles y estadísticas |
| Archivos | Exploración, transferencias y copias de seguridad |
| Galería | Grabaciones, capturas y edición rápida |
| Herramientas | Juegos, aplicaciones, OBS y diagnósticos |
| Configuración | Apariencia, rendimiento, atajos, módulos y actualizaciones |

- [x] Inicio con Conexión, Archivos y Configuración en español.
- [x] Añadir Pantalla, Galería y Herramientas. Mantener las opciones avanzadas plegadas.
- [ ] Conservar el acento verde de las maquetas, permitir personalizarlo y añadir negro OLED.
- [x] Guardar tema y estado de la barra lateral.
- [ ] Guardar tamaño y posición entre sesiones.
- [ ] Permitir desactivar las animaciones y navegar con teclado.

### Pantalla y modos de uso

- [ ] Normal con panel izquierdo y pantalla a la derecha, sin abrir una segunda ventana.
- [ ] Compacto con barra de iconos e inmersivo con solo la imagen del dispositivo.
- [ ] Flotante (PiP) redimensionable y siempre visible, activado a petición.
- [ ] Gaming con prioridad a la fluidez y a la reducción de latencia.
- [ ] Presentación con pantalla completa, cursor destacado y anotaciones.
- [ ] Escritorio en teléfonos Android compatibles.
- [ ] Grabación en segundo plano al minimizar VyCast.
- [ ] Ajustar zoom, proporción original, tamaño automático, rotación manual y recorte de bordes negros.
- [ ] Mantener la correspondencia entre el puntero y la pantalla tras cada giro o cambio de escala.
- [ ] Ofrecer Grabar, Captura, Audio, Girar, pantalla completa y Desconectar dentro de la misma ventana.

### Dispositivo y controles rápidos

- [x] Identificar el modelo Android autorizado y permitir activar o desactivar control y audio antes de conectar.
- [ ] Mostrar estado, batería, temperatura, conexión, resolución, FPS y bitrate cuando estén disponibles.
- [ ] Apagar y volver a encender la pantalla física de Android sin cortar la imagen. Mantener el dispositivo despierto.
- [ ] Controles de volumen, brillo compatible, bloqueo y panel de notificaciones.
- [ ] Botones Inicio, Atrás y Aplicaciones recientes.
- [ ] Suspender y reactivar el control remoto sin finalizar la sesión.

### Grabación, replay y capturas

- [x] Grabar el flujo de prueba en MKV sin recodificar y guardar capturas PNG.
- [ ] Grabar, pausar, reanudar y detener sesiones móviles sin perder la conexión.
- [ ] Iniciar grabación automáticamente por perfil y elegir MKV o MP4 cuando sea compatible.
- [ ] Grabar solo audio, añadir micrófono del PC y separar las pistas de voz y dispositivo.
- [ ] Incorporar webcam y ofrecer composición mediante la GPU del PC cuando haga falta recodificar.
- [ ] Dividir grabaciones por tiempo o tamaño y avisar si queda poco espacio.
- [ ] Recuperar archivos interrumpidos y permitir recortes sin recodificar en fotogramas clave.
- [ ] Replay opcional en el PC, desactivado por defecto. Ofrecer 15, 30, 60, 120 y 300 segundos o duración personalizada.
- [ ] Mostrar el coste estimado de memoria del replay y limitar su búfer.
- [ ] Capturar PNG, JPG o WebP, copiar al portapapeles y elegir región o secuencia.
- [ ] Editar capturas con recorte, flechas, texto y desenfoque.

### Juegos y perfiles

- [x] Elegir 1080p o 720p, 60 o 30 FPS y 8, 16 o 24 Mbps en Android.
- [x] Implementar los perfiles siguientes. Los valores son objetivos sujetos al dispositivo y al transporte.

| Perfil | Resolución | FPS | Mbps orientativos |
| --- | --- | --- | --- |
| Ahorro | 720p | 30 | 4 |
| Equilibrado | 1080p | 60 | 12 |
| Alta calidad | 1080p | 60 | 24 |
| Gaming | 1080p | Hasta 120 | 16 |
| Ultra | 1080p | Hasta 120 | 40 |
| Personalizado | Seleccionable | Seleccionable | Seleccionable |

- [x] Mantener 1080p y 60 FPS como objetivo inicial, respetando la proporción del móvil.
- [ ] Ampliar Ultra con resolución nativa y hasta 80 Mbps y Gaming hasta 35 Mbps.
- [ ] Ajustar calidad automáticamente si empeora la conexión, con opción de fijarla.
- [ ] Reducir colas de vídeo y probar 90 y 120 FPS en equipos compatibles.
- [ ] Mapear teclas a posiciones táctiles de Android y reenviar mandos donde esté permitido.
- [ ] Guardar perfiles por juego y mostrar FPS, bitrate y tiempos de procesamiento sobre la imagen.
- [ ] Integrar replay y apagado de pantalla física en el modo Gaming.

### Archivos y galería

- [x] Abrir la carpeta local, listar grabaciones y capturas y cambiar su ubicación.
- [x] Enviar o recibir un archivo de Descargas de Android mediante ADB.
- [ ] Explorador con búsqueda, carpetas favoritas, espacio disponible y vistas previas de fotos, vídeos y documentos.
- [ ] Arrastrar y soltar en ambos sentidos, con selección múltiple y carpetas completas.
- [ ] Crear, renombrar, mover y eliminar con confirmación y permisos adecuados.
- [ ] Transferencias simultáneas con progreso, velocidad, tiempo restante, cancelación, reanudación y comprobación de integridad.
- [ ] Sincronizar carpetas elegidas, respaldar fotos y vídeos y detectar duplicados.
- [ ] Separar la Galería del explorador y añadir acceso a los editores rápidos.

### Portapapeles y aplicaciones

- [ ] Copiar texto en ambos sentidos y compartir enlaces e imágenes.
- [ ] Ofrecer sincronización e historial opcionales, desactivados inicialmente, con opción de borrar el historial.
- [ ] Listar y abrir aplicaciones Android, mostrar versión y espacio ocupado.
- [ ] Permitir instalar APK y desinstalar aplicaciones con confirmación explícita.
- [ ] Guardar favoritas y crear accesos directos de Windows que abran la app del móvil conectado.

### Conexión inteligente

- [x] Buscar Android al entrar en su sección y orientar ante errores de autorización USB.
- [x] Activar manualmente el receptor AirPlay con PIN de sesión.
- [ ] Detectar al conectar el cable y reconectar automáticamente dispositivos autorizados.
- [x] Emparejar Android inalámbricamente con código.
- [ ] Añadir QR cuando sea compatible.
- [ ] Gestionar dispositivos de confianza, historial, nombres personalizados y último perfil.
- [ ] Alternar USB y Wi-Fi cuando ambos estén disponibles.
- [ ] Mostrar el asistente solo la primera vez, con ayuda accesible y diagnóstico de red y controladores.

### OBS, cámara y videollamadas

- [ ] Proporcionar una fuente limpia de vídeo para OBS, sin controles de VyCast.
- [ ] Ofrecer cámara virtual de Windows y usar la cámara del teléfono como webcam donde sea compatible.
- [ ] Verificar compartir pantalla en Discord, Teams y Zoom.
- [ ] Capturar audio por separado y configurar superposiciones.

### Atajos

- [x] F11, Ctrl+R, Ctrl+S y Ctrl+M en el reproductor local.
- [ ] Extender los atajos a sesiones móviles, permitir reasignarlos y evitar conflictos con el control del teléfono.

| Teclas propuestas | Acción | Teclas propuestas | Acción |
| --- | --- | --- | --- |
| F11 | Pantalla completa | Ctrl+R | Grabar |
| Ctrl+S | Captura | Ctrl+M | Silenciar |
| Ctrl+T | Siempre visible | Ctrl+H | Ocultar interfaz |
| Ctrl+G | Gaming | Ctrl+E | Archivos |
| Ctrl+L | Girar | Ctrl+B | Contraer barra |
| Alt+F10 | Guardar replay | | |

### Rust, módulos y distribución

- [ ] Migrar la lógica, preferencias y gestión de sesiones a Rust. Validar la paridad con la versión anterior antes de sustituirla.
- [ ] Evaluar Slint o Win32 con windows-rs y las APIs nativas Direct3D, Media Foundation y WASAPI.
- [ ] Mantener scrcpy y UxPlay como componentes independientes mientras se evalúan alternativas.
- [ ] Separar el núcleo obligatorio de Android, AirPlay, grabación avanzada, Gaming, OBS y cámara virtual.
- [ ] Descargar, verificar, actualizar y desinstalar cada módulo por separado.
- [ ] Ofrecer canales estable y de prueba, actualizaciones desde la app y vuelta a una versión anterior.
- [ ] Mantener una edición portable y comprobar el uso sin Internet después de instalar módulos.
- [ ] Sustituir la demo incluida por una prueba generada en tiempo real y reducir dependencias duplicadas.

## Rendimiento

**Referencia de 0.3.** En otra captura del usuario, Windows agrupó VyCast (21,8 MB), scrcpy (34,9 MB) y ADB (1,1 MB). El conjunto usaba 57,8 MB y 0,2 % de CPU en ese instante. Las condiciones no permiten inferir una regresión entre versiones.

**Referencia de 0.2.** El ZIP analizado ocupaba 212,2 MiB y 463,6 MiB extraído. La captura del usuario con Android mostró 12,9 MB para VyCast y 35,8 MB para scrcpy, en total 48,7 MB y aproximadamente 0,2 % de CPU en ese instante. Falta medir sesiones prolongadas con movimiento.

| Escenario | Objetivo propuesto de RAM total sin replay |
| --- | --- |
| Reposo | 5–15 MB |
| Búsqueda de dispositivos | 10–20 MB |
| Android conectado | 30–50 MB |
| Android grabando | 35–65 MB |
| iPhone conectado | 50–100 MB |
| Minimizado sin conexión | Menos de 10 MB |

- [ ] Medir en Windows todos los procesos y comparar las mismas sesiones antes y después de cada optimización.
- [ ] Evaluar descarga base de 5–15 MB e instalación base de 15–35 MB, excluyendo módulos. Medir el tamaño completo por separado.
- [ ] Medir arranque y CPU en reposo con metas provisionales de menos de un segundo y 0,5 %.
- [ ] Cargar módulos bajo demanda, liberar recursos al desconectar y evitar procesos residentes innecesarios.
- [ ] Priorizar eventos, aceleración GPU y menos copias de vídeo. Mantener el núcleo sin navegador integrado, publicidad ni telemetría.

## Pruebas

- [ ] Confirmar en Android real la autorización, el control, las rotaciones, el audio y un MKV reproducible tras desconectar. Verificar que un archivo enviado y recuperado conserva su contenido.
- [ ] Confirmar en iPhone y iPad reales el anuncio de VyCast, el PIN, audio e imagen, cambio de orientación, MP4 reproducible y reconexión. Probar una red privada con el firewall de Windows activo.

### Investigación de un emisor iOS propio para USB
- [ ] Preparar en Xcode una app Swift y una extensión Broadcast Upload de ReplayKit. Inicio y fin explícitos desde iOS.
- [ ] Medir frecuencia de muestras, rotaciones, audio disponible, temperatura y límites de memoria de la extensión en equipo físico. Excluir contenido protegido.
- [ ] Codificar H.264 de baja latencia con VideoToolbox, conservar PTS y comprobar fotogramas clave. Validar un adaptador al receptor antes de fijar el protocolo definitivo.
- [ ] Comparar USB (controladores Apple y canal de datos a una app propia) y Wi-Fi local con emparejamiento. No asumir que USB expone la pantalla por sí solo.
- [ ] Documentar por modelo y versión de iOS las pruebas con y sin grabación en el PC.

### Medición y compatibilidad
- [ ] Medir latencia p50/p95 con cámara rápida y contador en pantalla. Registrar fotogramas perdidos, consumo, deriva audiovisual y estabilidad durante sesiones largas.
- [ ] Probar D3D11VA, separar la escritura en disco con cola acotada, manejar desconexiones y falta de espacio.
- [ ] Evaluar teclado y ratón por Bluetooth HID y AssistiveTouch. Validar límites de gestos y compatibilidad de adaptadores antes de prometer control.
- [ ] Prototipar transferencia bidireccional de archivos con el selector de documentos de iOS y permisos explícitos.

- [x] [Probar consola, rutas y directorio](https://github.com/FaridZC/VyCast/actions/runs/51001623088). UxPlay independiente abrió el puerto en las cinco variantes. El [arranque desde Qt](https://github.com/FaridZC/VyCast/actions/runs/51000838874) falló. [El diagnóstico en Windows](https://github.com/FaridZC/VyCast/actions/runs/51001979090) confirmó 0xc000001d incluso con entrada nula.
- [x] Sustituir la compilación nativa de UxPlay por x64 genérico y verificar las opciones de compilación. El binario 0.3.1 contenía instrucciones AVX-512 como vinserti64x2.
- [x] [Arranque del paquete 0.3.1 en Windows](https://github.com/FaridZC/VyCast/actions/runs/50999978587). UxPlay siguió activo en tres configuraciones durante nueve segundos cada una.
- [x] Aislar GStreamer, ofrecer modo compatible y conservar el diagnóstico de cierre de AirPlay.
- [ ] Confirmar en el PC afectado que AirPlay permanece activo y aparece en Duplicar pantalla.

## Bitácora

| Entrega | Cambio y evidencia | Pendiente |
| --- | --- | --- |
| 0.1 | Receptor de laboratorio, grabación y capturas | Pruebas largas |
| 0.2 | [Compilación y pruebas de Windows](https://github.com/FaridZC/VyCast/actions/runs/50466852765). Duplicación Android observada por el usuario | Completar la matriz de dispositivos |
| 0.2 · Distribución | [Publicación de prueba verificada](https://github.com/FaridZC/VyCast/actions/runs/50467450898) | Actualización desde la aplicación |
| Plan de 0.3 | Maquetas aprobadas y seguimiento consolidado | Implementar el rediseño y medirlo |
| 0.3 · Primera entrega | Núcleo Rust parcial, interfaz, visor experimental, conexión y perfiles. Pruebas Rust, navegación simulada, dos segmentos y 1080p60 por TCP y archivo en Linux. | Validar hardware, grabación dinámica y módulos |
| 0.3.1 | Panel Gamer, selección de entrada, diagnóstico de MIUI y perfiles y métricas en Rust. [Pruebas y publicación en Windows](https://github.com/FaridZC/VyCast/actions/runs/50995424965). Cuatro pruebas Rust, perfiles, panel simulado, visor y grabación 1080p60. | Validar control y métricas en móviles físicos. |
| 0.3.2 | Corrección de CPU de UxPlay, reintento en Rust y paquete reducido. En Linux pasaron cinco pruebas Rust, perfiles y grabación local y TCP. [Windows y publicación](https://github.com/FaridZC/VyCast/actions/runs/51002672347). Compilación x64 genérica, visor, perfiles, Rust, grabación local y TCP y UxPlay activo a los 12 s en ambos modos. | Confirmar descubrimiento, PIN, vídeo, sonido, reconexión y MP4 en iPhone físico. |

**Mantenimiento.** En cada cambio, actualiza las casillas afectadas, registra la evidencia y deja explícito qué falta. Si una función se entrega parcialmente, separa la parte terminada de la pendiente. Añade una fila a la bitácora por entrega y enlaza las pruebas disponibles.
