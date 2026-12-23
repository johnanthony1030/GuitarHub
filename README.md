# GuitarHub (C++20 / JUCE 8)

A real-time desktop guitar workstation built in modern C++20 and the JUCE audio/GUI framework.

## Features
- **Interactive Fretboard & Scale Explorer:** Dynamic mapping of 7 musical modes/scales across a 12-fret rosewood interface.
- **Chord Voicing Library & Karplus-Strong Synth:** 6-voice polyphonic physical-modeling string synthesizer supporting directional downstrokes, upstrokes, and percussive palm mutes.
- **Real-Time Chromatic Tuner:** Lock-free autocorrelation pitch detection with parabolic sub-sample interpolation and GuitarTuna-style tuning guidance.
- **Sample-Accurate Rhythm Engine & Instructor:** 8-step eighth-note groove sequencer with live beat tracking and strumming coaching.

## Build Instructions (Windows / CMake)
```bash
git clone --depth 1 --branch 8.0.4 https://github.com
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
