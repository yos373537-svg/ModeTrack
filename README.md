# ModeTrack 1.0.0

## Opción A: compilar en la nube (sin instalar nada)
1. Crea un repositorio en GitHub y sube TODO el contenido de esta carpeta (incluida `.github`).
2. Pestaña **Actions** → "Compilar ModeTrack" → **Run workflow**.
3. Al terminar, descarga el artefacto `ModeTrack-VST3-Windows-x64`.
4. Copia la carpeta `ModeTrack.vst3` a `C:\Program Files\Common Files\VST3\`.

## Opción B: compilar en tu PC
Requiere Visual Studio 2022 ("Desarrollo para escritorio con C++"), CMake 3.22+ y Git.

    cmake -B build -G "Visual Studio 17 2022" -A x64
    cmake --build build --config Release
    ctest --test-dir build -C Release

Instalador: abre `installer/ModeTrack.iss` con Inno Setup 6.

## En el DAW
- FL Studio: Options → Manage plugins → Find installed plugins.
- Cubase: Studio → VST Plug-in Manager → volver a escanear.

## Notas técnicas
- Cadena: Gate → AutoTune → Compressor → EQ → De-Esser → Stereo → Delay → Reverb → Output.
- Latencia: unos 21 ms (afinador), informada al DAW. Es alta para monitorizarse al grabar.
- El afinador es monofónico: una sola voz, sin acordes. No preserva formantes.
- Elige Key y Scale según tu canción. Los presets de fábrica no los cambian.
- Presets propios: `Documentos\ModeTrack\Presets`.

## Antes de distribuirlo
- JUCE es AGPLv3 o licencia comercial: revisa https://juce.com según tu caso.
- "Auto-Tune" es marca de Antares. Para vender el plugin, renombra el módulo (p. ej. "Pitch").
