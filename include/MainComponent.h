#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "Fretboard.h"
#include "MusicTheory.h"
#include "GuitarSynth.h"
#include "TunerEngine.h"
#include "RhythmEngine.h"

class MainComponent : public juce::AudioAppComponent, private juce::Timer {
public:
    MainComponent();
    ~MainComponent() override;

    void prepareToPlay(int samplesPerBlockExpected, double sampleRate) override;
    void getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill) override;
    void releaseResources() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& event) override;

private:
    void timerCallback() override;

    Fretboard fretboard;
    MusicTheory theory;
    GuitarSynth synth;
    TunerEngine tuner;
    RhythmEngine rhythm;

    juce::ComboBox rootSelector;
    juce::ComboBox scaleSelector;
    juce::ComboBox chordSelector;
    juce::TextButton strumButton{ "Strum Once" };

    // Rhythm & Instructor Controls
    juce::ComboBox rhythmSelector;
    juce::TextButton playRhythmButton{ "Play Groove" };
    juce::Slider bpmSlider;

    // Tuner Bypass Toggle
    juce::TextButton tunerToggleButton{ "Tuner: ON" };
    std::atomic<bool> tunerEnabled{ true };

    std::string currentRoot = "A";
    std::string currentScale = "Minor Pentatonic";
    std::vector<ChordVoicing> availableChords;
    int selectedChordIndex = 0;

    void updateTheorySelection();
    void updateChordSelection();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
