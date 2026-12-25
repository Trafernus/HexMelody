# Ghost Melodys: interfaz nueva y marca DJAMP

Aprobado el 25-12-2026 sobre maqueta (principal, ajustes, batería).

**Por qué:** la interfaz tenía unos 40 controles iguales a la vez. Debe verse como un plugin comercial
y fijar un aspecto común para los próximos plugins de DJAMP.

**Objetivos:** mismas funciones, unos 29 controles visibles, jerarquía clara, marca reutilizable.
**No se toca:** sonido, generación, formato de los proyectos guardados, votos guardados.
**Evitar:** perillas o medidores de adorno que no controlen nada; copiar la marca del plugin de referencia.

## Enfoques
- **Elegido: dibujo vectorial con JUCE**, con la marca en `Brand/`. Nítido en cualquier pantalla y reutilizable.
- Imágenes de fondo: más textura, pero borroso al ampliar y hay que rehacerlo en cada plugin.

## Pantalla (1140 x 760)
- **Franja izquierda:** logo y nombre del plugin en vertical.
- **Barra superior:** escuchar, presets y favoritos, votos, Generar, capturar (y sugerencias tras capturar),
  mensajes, vistas (melodía, batería, sonido/FX) y ajustes.
- **Izquierda:** círculo de quintas, género, ánimo, progresión, notas, compatibilidad y guía.
- **Centro:** piano roll con herramientas de notas, batería, sonido/FX o guía.
- **Derecha:** tarjeta de melodía, acordes y bajo (seleccionar, regenerar, arrastrar, tipo) y arrastrar todo.
- **Ajustes:** tonalidad, escala, compás, duración, sección, patrón, referencia, Auto, modo avanzado,
  generar para mí y guardar .mid.

## Reglas de marca
- Fondo azul noche; azul hielo para lo activo; cobre y violeta para distinguir partes.
- Un solo botón de acero con corte diagonal por plugin: la acción principal.
- Saira (títulos) y Saira Semi Condensed (controles), licencia OFL.
