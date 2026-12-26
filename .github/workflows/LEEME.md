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
7. Tamaño: tira de la esquina inferior derecha. El botón de arriba a la derecha cambia a la vista compacta.

Escala, compás, sección, patrón, artista de referencia, tamaño, Auto y guardar .mid están en Ajustes.
Las referencias usan rasgos de estilo (ritmo, acordes, registro); no copian canciones.

## Marca
La carpeta `Brand/` tiene el aspecto común de los plugins de DJAMP. Ver `Brand/LEEME.md`.

## Probar la interfaz
    cmake -B build -DGHOST_TESTS=ON
    cmake --build build --config Release --target GhostTest

El programa pulsa los controles, comprueba el resultado y guarda capturas en `capturas/`.
