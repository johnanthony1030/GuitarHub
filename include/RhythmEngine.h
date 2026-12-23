#pragma once
#include <string>
#include <vector>
#include <array>
#include <atomic>
#include "GuitarSynth.h"

enum class StrumAction {
    Rest,       // . (Keep hand moving, don't hit strings)
    Down,       // D (Downstroke: Low E -> High E)
    Up,         // U (Upstroke: High E -> Low E)
    Mute        // X (Percussive palm-mute "chuck")
};

struct RhythmPattern {
    std::string name;
    int defaultBpm;
    std::array<StrumAction, 8> steps; // 8 eighth-note subdivisions: 1 & 2 & 3 & 4 &
    std::string instructorTip;        // Human coaching advice on feel & hand motion
};

class RhythmEngine {
private:
    std::vector<RhythmPattern> patterns;
    int selectedPatternIndex = 0;
    double sampleRate = 44100.0;
    double sampleCounter = 0.0;

    std::atomic<int> bpm{ 95 };
    std::atomic<bool> playing{ false };
    std::atomic<int> currentStep{ -1 };

public:
    RhythmEngine();

    void prepare(double newSampleRate);
    void setPattern(int index);
    void setBpm(int newBpm);
    void setPlaying(bool shouldPlay);

    bool isPlaying() const { return playing.load(); }
    int getBpm() const { return bpm.load(); }
    int getCurrentStep() const { return currentStep.load(); }
    const RhythmPattern& getCurrentPattern() const { return patterns[selectedPatternIndex]; }
    const std::vector<RhythmPattern>& getAllPatterns() const { return patterns; }

    // Called sample-by-sample on the real-time audio thread
    void processSample(GuitarSynth& synth, const std::array<int, 6>& activeChordFrets);
};
