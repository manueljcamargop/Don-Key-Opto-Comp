# LA-2A Optical Leveling Amplifier (VST3 / Standalone)

Emulación en C++ (JUCE) del compresor óptico clásico **Teletronix LA-2A**.

## Características principales

- **Celda electro-óptica T4B (`Source/DSP/T4BCell.h`)**:
  - Ataque rápido (~10 ms).
  - Relajación program-dependent en dos etapas: recuperación inicial rápida (~60 ms) + cola de memoria lenta (~1.8 s).
  - Modos **Compress** (~3.5:1 soft-knee) y **Limit** (~10:1+).
- **Etapa de tubos y transformador (`Source/DSP/TubeStage.h`)**:
  - Saturación asimétrica suave tipo triodo (12AX7A / 12BH7) con bloqueo de DC y suavizado de altas frecuencias del transformador de salida.
- **Filtro Sidechain R37 (`Source/DSP/SidechainFilter.h`)**:
  - Trim **R37 HF Emphasis** (realce high-shelf de hasta +10 dB sobre 1.2 kHz en el detector) y paso alto subsónico (~30 Hz).
- **Interfaz vintage**:
  - Panel frontal estilo rack 2U en aluminio cepillado, perillas bakelite **Gain** y **Peak Reduction**, lámpara piloto, control **Mix** paralelo y medidor **VU** con modos **GR**, **+4 dB** y **+10 dB**.

## Compilación

1. Clonar JUCE (probado con JUCE 9.0.7) en `third_party/JUCE`:
   ```bash
   git clone --depth 1 --branch 9.0.7 https://github.com/juce-framework/JUCE.git third_party/JUCE
   ```
2. Configurar y compilar:
   ```bash
   cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
   cmake --build build --target LA2ACompressor_VST3 la2a_dsp_tests
   ctest --test-dir build --output-on-failure
   ```
El bundle `.vst3` compilado quedará en `build/LA2ACompressor_artefacts/Release/VST3/`.
