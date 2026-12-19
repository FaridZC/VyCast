# Hitos de VyCast

## 0.1 · Receptor de laboratorio
- [x] Vista previa, audio local, captura PNG y grabación MKV sin recodificar.
- [x] Entrada desde archivo o flujo Matroska TCP local.
- [x] Prueba automatizada con H.264 y AAC y flujo de compilación para Windows.

## 0.2 · Prueba con iPhone/iPad
- [ ] Preparar en Xcode una app Swift y una extensión Broadcast Upload de ReplayKit. Inicio y fin explícitos desde iOS.
- [ ] Medir frecuencia de muestras, rotaciones, audio disponible, temperatura y límites de memoria de la extensión en equipo físico. Excluir contenido protegido.
- [ ] Codificar H.264 de baja latencia con VideoToolbox, conservar PTS y comprobar fotogramas clave. Validar un adaptador al receptor antes de fijar el protocolo definitivo.
- [ ] Comparar USB (controladores Apple y canal de datos a una app propia) y Wi-Fi local con emparejamiento. No asumir que USB expone la pantalla por sí solo.
- [ ] Documentar por modelo y versión de iOS las pruebas con y sin grabación en el PC.

## Rendimiento y siguientes funciones
- [ ] Medir latencia p50/p95 con cámara rápida y contador en pantalla. Registrar fotogramas perdidos, consumo, deriva audiovisual y estabilidad durante sesiones largas.
- [ ] Probar D3D11VA, separar la escritura en disco con cola acotada, manejar desconexiones y falta de espacio.
- [ ] Evaluar teclado y ratón por Bluetooth HID y AssistiveTouch. Validar límites de gestos y compatibilidad de adaptadores antes de prometer control.
- [ ] Prototipar transferencia bidireccional de archivos con el selector de documentos de iOS y permisos explícitos.
