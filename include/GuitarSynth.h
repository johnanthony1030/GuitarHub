#pragma once
#include <vector>
#include <array>
#include <random>

class GuitarSynth {
private:
    struct StringVoice {
        std::vector<float> delayLine;
        size_t writeIndex = 0;
        bool active = false;
        float decay = 0.996f;
        int delaySamples = 0; // Staggers notes for realistic chord strumming
    };

    std::array<StringVoice, 6> voices;
    double sampleRate = 44100.0;
    std::mt19937 rng{ std::random_device{}() };
    std::uniform_real_distribution<float> noiseDist{ -0.5f, 0.5f };

public:
    void prepare(double newSampleRate);
    
    // Pluck a single string (0 = Low E, 5 = High E) at a specific frequency (Hz)
    void pluckString(int stringIndex, float frequencyHz, int startDelaySamples = 0);
    

        // Strum a full 6-string chord voicing (downstroke = true: Low E -> High E; false: Upstroke)
    void strumChord(const std::array<int, 6>& frets, bool downstroke = true);

    // Percussive "Chuck" / Palm Mute strum
    void muteStrum();


    // Called at 44,100+ Hz by the Windows audio driver to generate the next audio sample
    float getNextSample();

    // Helper: Convert string index (0-5) + fret number to exact Hz
    static float getFrequencyHz(int stringIndex, int fret);
};
