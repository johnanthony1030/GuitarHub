#include "TunerEngine.h"
#include <cmath>
#include <array>
#include <algorithm>

void TunerEngine::prepare(double newSampleRate) {
    sampleRate = newSampleRate;
    ringBuffer.assign(4096, 0.0f); // Larger window (~92ms) for rock-solid low E (82.4 Hz) detection
    writePos = 0;
    samplesSinceLastAnalysis = 0;
}

void TunerEngine::pushSample(float sample) {
    if (ringBuffer.empty()) return;

    ringBuffer[writePos] = sample;
    writePos = (writePos + 1) % ringBuffer.size();
    samplesSinceLastAnalysis++;

    // Run pitch detection ~25 times per second
    if (samplesSinceLastAnalysis >= 1764) {
        samplesSinceLastAnalysis = 0;
        float freq = computePitchAutocorrelation();
        if (freq > 65.0f && freq < 1100.0f) {
            float prev = detectedFreq.load(std::memory_order_relaxed);
            float smoothed = (prev > 0.0f && std::abs(freq - prev) < 15.0f)
                             ? (0.75f * prev + 0.25f * freq)
                             : freq;
            detectedFreq.store(smoothed, std::memory_order_relaxed);
            signalActive.store(true, std::memory_order_relaxed);
            holdFrames = 38; // Hold reading for ~1.5 seconds (38 frames @ 25Hz)
        } else if (holdFrames > 0) {
            holdFrames--; // Keep displaying last locked frequency while string decays
        } else {
            signalActive.store(false, std::memory_order_relaxed);
            detectedFreq.store(0.0f, std::memory_order_relaxed);
        }
    }
}


float TunerEngine::computePitchAutocorrelation() const {
    const size_t N = ringBuffer.size();
    std::vector<float> frame(N);

    float rms = 0.0f;
    for (size_t i = 0; i < N; ++i) {
        float val = ringBuffer[(writePos + i) % N];
        frame[i] = val;
        rms += val * val;
    }
    rms = std::sqrt(rms / static_cast<float>(N));

    // Sensitive gate for laptop mics & passive guitar pickups
    if (rms < 0.0015f) return 0.0f;

    size_t minLag = static_cast<size_t>(sampleRate / 1000.0);
    size_t maxLag = std::min(N / 2, static_cast<size_t>(sampleRate / 65.0));

    std::vector<float> corr(maxLag + 1, 0.0f);
    float bestCorrelation = 0.0f;
    size_t bestLag = 0;

    for (size_t lag = minLag; lag <= maxLag; ++lag) {
        float sum = 0.0f;
        float normA = 0.0f;
        float normB = 0.0f;

        // Stride by 2 for 2x faster real-time DSP execution
        for (size_t i = 0; i < N - lag; i += 2) {
            sum += frame[i] * frame[i + lag];
            normA += frame[i] * frame[i];
            normB += frame[i + lag] * frame[i + lag];
        }

        float denom = std::sqrt(normA * normB);
        float normalizedCorr = (denom > 0.0f) ? (sum / denom) : 0.0f;
        corr[lag] = normalizedCorr;

        if (normalizedCorr > 0.72f && normalizedCorr > bestCorrelation) {
            bestCorrelation = normalizedCorr;
            bestLag = lag;
        } else if (bestCorrelation > 0.72f && normalizedCorr < bestCorrelation * 0.85f) {
            break;
        }
    }

    if (bestLag <= minLag || bestLag >= maxLag) return 0.0f;

    // Parabolic interpolation for sub-sample pitch precision
    float y0 = corr[bestLag - 1];
    float y1 = corr[bestLag];
    float y2 = corr[bestLag + 1];
    float denom = (2.0f * y1 - y0 - y2);
    float delta = (std::abs(denom) > 1e-6f) ? 0.5f * (y0 - y2) / denom : 0.0f;

    double refinedLag = static_cast<double>(bestLag) + static_cast<double>(delta);
    return static_cast<float>(sampleRate / refinedLag);
}

TunerReading TunerEngine::getLatestReading() const {
    TunerReading reading;
    if (!signalActive.load(std::memory_order_relaxed)) return reading;

    float freq = detectedFreq.load(std::memory_order_relaxed);
    if (freq <= 0.0f) return reading;

    float exactMidi = 69.0f + 12.0f * std::log2(freq / 440.0f);
    int nearestMidi = static_cast<int>(std::round(exactMidi));
    float cents = (exactMidi - static_cast<float>(nearestMidi)) * 100.0f;

    static const std::array<std::string, 12> noteNames = {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
    };

    int noteIndex = ((nearestMidi % 12) + 12) % 12;
    int octave = (nearestMidi / 12) - 1;

    reading.noteName = noteNames[noteIndex] + std::to_string(octave);
    reading.frequencyHz = freq;
    reading.centsOff = cents;
    reading.isSignalDetected = true;
    return reading;
}
