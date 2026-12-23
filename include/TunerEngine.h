#pragma once
#include <vector>
#include <string>
#include <atomic>

struct TunerReading {
    std::string noteName = "--";
    float frequencyHz = 0.0f;
    float centsOff = 0.0f; // -50 (flat) to +50 (sharp)
    bool isSignalDetected = false;
};

class TunerEngine {
private:
    double sampleRate = 44100.0;
    std::vector<float> ringBuffer;
    size_t writePos = 0;
    size_t samplesSinceLastAnalysis = 0;

    int holdFrames = 0;

    // Lock-free atomics for thread-safe communication between Audio Thread & GUI Thread
    std::atomic<float> detectedFreq{ 0.0f };
    std::atomic<bool> signalActive{ false };

    float computePitchAutocorrelation() const;

public:
    void prepare(double newSampleRate);
    
    // Called on the real-time audio thread for every incoming microphone sample
    void pushSample(float sample);

    // Called on the GUI thread to read the latest pitch and cents deviation
    TunerReading getLatestReading() const;
};
