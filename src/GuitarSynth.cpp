#include "GuitarSynth.h"
#include <cmath>
#include <algorithm>

void GuitarSynth::prepare(double newSampleRate) {
    sampleRate = newSampleRate;
}

float GuitarSynth::getFrequencyHz(int stringIndex, int fret) {
    constexpr std::array<int, 6> openMidiNotes = { 40, 45, 50, 55, 59, 64 };
    int midiNote = openMidiNotes[stringIndex] + fret;
    return 440.0f * std::pow(2.0f, (midiNote - 69) / 12.0f);
}

void GuitarSynth::pluckString(int stringIndex, float frequencyHz, int startDelaySamples) {
    if (stringIndex < 0 || stringIndex >= 6 || frequencyHz <= 20.0f) return;

    auto& voice = voices[stringIndex];
    size_t bufferLength = static_cast<size_t>(sampleRate / frequencyHz);
    if (bufferLength < 2) bufferLength = 2;

    voice.delayLine.resize(bufferLength);
    for (size_t i = 0; i < bufferLength; ++i) {
        voice.delayLine[i] = noiseDist(rng);
    }

    voice.writeIndex = 0;
    voice.delaySamples = startDelaySamples;
    voice.decay = 0.9965f;
    voice.active = true;
}

void GuitarSynth::strumChord(const std::array<int, 6>& frets, bool downstroke) {
    int strumStepSamples = static_cast<int>(sampleRate * (downstroke ? 0.028 : 0.018));
    int activeCount = 0;

    if (downstroke) {
        for (int s = 0; s < 6; ++s) {
            if (frets[s] >= 0) {
                pluckString(s, getFrequencyHz(s, frets[s]), activeCount * strumStepSamples);
                activeCount++;
            }
        }
    } else {
        for (int s = 5; s >= 1; --s) {
            if (frets[s] >= 0) {
                pluckString(s, getFrequencyHz(s, frets[s]), activeCount * strumStepSamples);
                activeCount++;
            }
        }
    }
}

void GuitarSynth::muteStrum() {
    for (int s = 0; s < 6; ++s) {
        auto& voice = voices[s];
        size_t bufferLength = 60 + s * 10;
        voice.delayLine.resize(bufferLength);
        for (size_t i = 0; i < bufferLength; ++i) {
            voice.delayLine[i] = noiseDist(rng) * 0.45f;
        }
        voice.writeIndex = 0;
        voice.delaySamples = s * 40;
        voice.decay = 0.82f;
        voice.active = true;
    }
}

float GuitarSynth::getNextSample() {
    float mixedOutput = 0.0f;

    for (auto& voice : voices) {
        if (!voice.active || voice.delayLine.empty()) continue;

        if (voice.delaySamples > 0) {
            voice.delaySamples--;
            continue;
        }

        size_t len = voice.delayLine.size();
        size_t nextIndex = (voice.writeIndex + 1) % len;

        float currentSample = voice.delayLine[voice.writeIndex];
        float nextSample = voice.delayLine[nextIndex];
        float filtered = voice.decay * 0.5f * (currentSample + nextSample);

        voice.delayLine[voice.writeIndex] = filtered;
        voice.writeIndex = nextIndex;

        mixedOutput += currentSample * 0.35f;
    }

    return std::clamp(mixedOutput, -1.0f, 1.0f);
}
