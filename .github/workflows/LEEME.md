# HEX Melody (VST3)
## Compilar en Windows
Requiere Visual Studio 2022 (C++ escritorio), CMake y Git.

    cmake -B build
    cmake --build build --config Release

Copia `build/HexMelody_artefacts/Release/VST3/HEX Melody.vst3` a `C:\Program Files\Common Files\VST3`.

Sin instalar nada: sube esta carpeta a un repo de GitHub, abre Actions y descarga el artefacto.

## Uso
1. Elige género y tonalidad (o haz clic en el círculo de quintas).
2. "Nueva idea" y "Escuchar / Parar" (o dale play al DAW).
3. Arrastra el MIDI a la pista de tu synth.
