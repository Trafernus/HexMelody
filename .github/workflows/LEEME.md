# Ghost Melodys (VST3)
## Compilar en Windows
Requiere Visual Studio 2022 (C++ escritorio), CMake y Git.

    cmake -B build
    cmake --build build --config Release

Copia `build/HexMelody_artefacts/Release/VST3/Ghost Melodys.vst3` a `C:\Program Files\Common Files\VST3`.

Sin instalar nada: sube esta carpeta a un repo de GitHub, abre Actions y descarga el artefacto.

## Uso
1. Elige un preset, o género, ánimo y tonalidad (clic en el círculo de quintas).
2. **Generar** crea una idea nueva; la flecha circular de cada tarjeta cambia solo esa parte.
3. Clic en una tarjeta para editar esa parte en el piano roll.
4. La **X** rechaza la idea: trae otra distinta al momento y evita en esta sesión lo que parece molestarte.
   La flecha de volver recupera la anterior. **Arreglar** conserva la melodía y corrige solo lo flojo.
5. **Elegir estructura** convierte el loop en canción. El coro usa tu loop, también lo que hayas editado a mano.
   Arrastra un bloque para moverlo; clic de nuevo para duplicar, cambiar, quitar o pedir otra versión.
6. Arrastra al DAW una parte (puntos de su tarjeta), una sección (bloque hacia abajo) o todo.
   Con la batería activada, "Arrastrar todo" y las secciones la incluyen.
7. **Motivo** dice qué hace la melodía (rápida, lenta, caminante, hipnótica...). **Rareza** rompe reglas a propósito.
   **Escena** fija la dirección creativa y los sonidos sin tocar las notas; el texto de abajo la explica.
8. **Solo escala**, bajo el piano roll, esconde las notas ajenas. Las que la melodía usa a propósito salen en cobre.
9. Tamaño: tira de la esquina inferior derecha. El botón de arriba a la derecha cambia a la vista compacta.

### Batería
Hay un patrón para versos y otro para coros, y la canción alterna entre ellos. Clic en el nombre de una pieza para cambiar
su sonido o cargar el tuyo; arrástralo para llevarte solo ese instrumento. **Arrastrar batería** crea una pista MIDI por
instrumento. **Mi carpeta** arma el kit con tus muestras por su nombre (kick, snare, hat...).

### Producción
- **Autoproducir** pone un sonido a cada parte según la escena.
- **Buscar mis VST** encuentra tus instrumentos VST3 y sus presets. No todos los VST enseñan sus presets: en esos, abre la
  ventana, elige el sonido y pulsa el corazón. Un nombre descriptivo ("pluck de playa") ayuda a que Autoproducir lo elija.
- Si un VST cierra el programa al cargarse, no se vuelve a abrir. Para reintentarlo, bórralo de `vst_bloqueados.txt`.
- **Enviar al DAW**:
  - Ableton Live: instala un conector la primera vez en la User Library que Live tenga configurada. Reinicia Live y elígelo en Preferencias > Link, Tempo y MIDI >
    Superficie de control > GhostMelodys. Si no sale en la lista, usa "Reinstalar el conector" y elige esa carpeta.
    Después, **Crear pistas en Live** pone en el Arrangement una pista MIDI por parte, con sus notas y su instrumento: tu VST
    (con su sonido inicial) o un sonido de Live parecido. Van detrás de lo que ya tengas. La flecha de al lado ofrece
    pistas de audio con el sonido exacto (Live 12.0.5).
  - Bitwig, Studio One (6.5+) o Cubase 14: guarda un `.dawproject` con notas, VST con su sonido y audio.
  - Cualquier otro: carpeta con un WAV por pista y el MIDI.
- El plugin tiene salidas separadas (melodía, acordes, bajo, contramelodía, batería) si las activas en el DAW.

Escala, compás, sección, patrón, artista de referencia, tamaño, Auto y guardar .mid están en Ajustes.
Las referencias usan rasgos de estilo (ritmo, acordes, registro); no copian canciones.

## Marca
La carpeta `Brand/` tiene el aspecto común de los plugins de DJAMP. Ver `Brand/LEEME.md`.

## Probar la interfaz
    cmake -B build -DGHOST_TESTS=ON
    cmake --build build --config Release --target GhostTest

El programa pulsa los controles, comprueba el resultado y guarda capturas en `capturas/`.
