# Don - key Opto comp (VST3 / Standalone)

Compresor óptico en C++ (JUCE) inspirado en el clásico **Teletronix LA-2A**, diseñado con la identidad visual **Don - Key Audio** (*By Manuel Camargo*).

## Características principales

- **Celda electro-óptica T4B (`Source/DSP/T4BCell.h`)**:
  - Palanca **Attack** de 3 posiciones: **Fast** (~1.5 ms), **Off** (~10 ms clásico T4B) y **Slow** (~35 ms).
  - Palanca **Release** de 3 posiciones: **Fast** (~25 ms / 450 ms), **Off** (~60 ms / 1.8 s program-dependent clásico T4B) y **Slow** (~140 ms / 3.5 s).
- **Etapa de tubos y transformador (`Source/DSP/TubeStage.h`)**:
  - Saturación asimétrica suave tipo triodo (12AX7A / 12BH7) con bloqueo de DC y suavizado de altas frecuencias del transformador de salida.
- **Vista Clásica y Auto View**:
  - **Classic View**: perillas **Gain** y **Peak Reduction**, palancas **Attack** y **Release**, medidor VU con botón directo **GR / Level**.
  - **Auto View**: presets (**Voz -10 dB**, **Percusión -7 dB**, **Otros -5 dB**), analizador de señal del DAW y **Auto Level**.
- **Interfaz redimensionable y Créditos**:
  - Escalado vectorial proporcional a gusto del usuario (por defecto `984 × 432`, persistente en el estado del plugin) y modal **Créditos** con el logotipo oficial de Don - Key Audio.

## Compilación

1. Clonar JUCE (probado con JUCE 9.0.7) en `third_party/JUCE`:
   ```bash
   git clone --depth 1 --branch 9.0.7 https://github.com/juce-framework/JUCE.git third_party/JUCE
   ```
2. Configurar y compilar (macOS Universal `arm64` + `x86_64`):
   ```bash
   cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64" -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0
   cmake --build build --target LA2ACompressor_VST3 la2a_dsp_tests
   ctest --test-dir build --output-on-failure
   ```
El bundle `.vst3` compilado quedará en `build/LA2ACompressor_artefacts/Release/VST3/Don - key Opto comp.vst3`.
