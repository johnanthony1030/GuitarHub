#include "RhythmEngine.h"

RhythmEngine::RhythmEngine() {
    using S = StrumAction;
    patterns = {
        {
            "1. Island / Pop Groove (D - D U - U D U)",
            95,
            { S::Down, S::Rest, S::Down, S::Up, S::Rest, S::Up, S::Down, S::Up },
            "Instructor: Keep your wrist swinging down-up nonstop like a pendulum! Miss the strings on beat '&' after 1, and '3', then catch the upbeat smoothly."
        },
        {
            "2. Classic Rock & Folk (D - D U D - D U)",
            110,
            { S::Down, S::Rest, S::Down, S::Up, S::Down, S::Rest, S::Down, S::Up },
            "Instructor: Accent beats 1 and 3 with a strong, confident downstroke across all 6 strings. Keep your grip relaxed so the upstrokes sound crisp."
        },
        {
            "3. Percussive Chuck Groove (D - X U - U X U)",
            92,
            { S::Down, S::Rest, S::Mute, S::Up, S::Rest, S::Up, S::Mute, S::Up },
            "Instructor: On beats 2 and 4 ('X'), rest the fleshy side of your strumming palm onto the strings right as you hit them for a snappy snare-drum 'chuck'!"
        },
        {
            "4. Afro-Highlife / Syncopated Pulse (D - U - D U - U)",
            105,
            { S::Down, S::Rest, S::Up, S::Rest, S::Down, S::Up, S::Rest, S::Up },
            "Instructor: Feel the bounce! Let beat 1 ring open, then snap your wrist upward on the '&' of 2 and '&' of 4 to create that infectious dance groove."
        },
        {
            "5. Blues Shuffle Drive (D - D U D - D U)",
            88,
            { S::Down, S::Rest, S::Down, S::Up, S::Down, S::Rest, S::Down, S::Up },
            "Instructor: Aim mostly for the thickest 3 bass strings (E, A, D) to get a warm, chunky blues rhythm. Dig in slightly harder on beats 2 and 4."
        }
    };
}

void RhythmEngine::prepare(double newSampleRate) {
    sampleRate = newSampleRate;
    sampleCounter = 0.0;
}

void RhythmEngine::setPattern(int index) {
    if (index >= 0 && index < static_cast<int>(patterns.size())) {
        selectedPatternIndex = index;
        bpm.store(patterns[index].defaultBpm);
        sampleCounter = 0.0;
        currentStep.store(-1);
    }
}

void RhythmEngine::setBpm(int newBpm) {
    bpm.store(std::clamp(newBpm, 50, 180));
}

void RhythmEngine::setPlaying(bool shouldPlay) {
    playing.store(shouldPlay);
    if (!shouldPlay) {
        currentStep.store(-1);
        sampleCounter = 0.0;
    }
}

void RhythmEngine::processSample(GuitarSynth& synth, const std::array<int, 6>& activeChordFrets) {
    if (!playing.load(std::memory_order_relaxed)) return;

    // Each step is 1 eighth-note (half a beat)
    double currentBpm = static_cast<double>(bpm.load(std::memory_order_relaxed));
    double samplesPerEighth = (sampleRate * 60.0) / currentBpm / 2.0;

    if (sampleCounter <= 0.0) {
        int nextStep = (currentStep.load(std::memory_order_relaxed) + 1) % 8;
        currentStep.store(nextStep, std::memory_order_relaxed);

        StrumAction action = patterns[selectedPatternIndex].steps[nextStep];
        if (action == StrumAction::Down) {
            synth.strumChord(activeChordFrets, true);
        } else if (action == StrumAction::Up) {
            synth.strumChord(activeChordFrets, false);
        } else if (action == StrumAction::Mute) {
            synth.muteStrum();
        }

        sampleCounter += samplesPerEighth;
    }

    sampleCounter -= 1.0;
}
