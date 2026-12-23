#include "MainComponent.h"

MainComponent::MainComponent() {
    // 1. Root & Scale Selectors
    std::vector<std::string> notes = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    for (int i = 0; i < notes.size(); ++i) rootSelector.addItem(notes[i], i + 1);
    rootSelector.setSelectedId(10);
    rootSelector.onChange = [this] { updateTheorySelection(); };
    addAndMakeVisible(rootSelector);

    std::vector<std::string> scales = {"Major", "Natural Minor", "Minor Pentatonic", "Major Pentatonic", "Blues", "Dorian", "Mixolydian"};
    for (int i = 0; i < scales.size(); ++i) scaleSelector.addItem(scales[i], i + 1);
    scaleSelector.setSelectedId(3);
    scaleSelector.onChange = [this] { updateTheorySelection(); };
    addAndMakeVisible(scaleSelector);

    // 2. Chord Selector
    availableChords = theory.getStandardChords();
    for (int i = 0; i < availableChords.size(); ++i) {
        chordSelector.addItem(availableChords[i].name, i + 1);
    }
    chordSelector.setSelectedId(1);
    chordSelector.onChange = [this] { updateChordSelection(); };
    addAndMakeVisible(chordSelector);

    strumButton.onClick = [this] {
        int chordIdx = (selectedChordIndex > 0) ? selectedChordIndex : 3; // Default G Major if none picked
        synth.strumChord(availableChords[chordIdx].frets, true);
    };
    addAndMakeVisible(strumButton);

    // 3. Rhythm & Instructor Controls
    const auto& patterns = rhythm.getAllPatterns();
    for (int i = 0; i < patterns.size(); ++i) {
        rhythmSelector.addItem(patterns[i].name, i + 1);
    }
    rhythmSelector.setSelectedId(1);
    rhythmSelector.onChange = [this] {
        rhythm.setPattern(rhythmSelector.getSelectedId() - 1);
        bpmSlider.setValue(rhythm.getBpm(), juce::dontSendNotification);
        repaint();
    };
    addAndMakeVisible(rhythmSelector);

    playRhythmButton.onClick = [this] {
        bool nextState = !rhythm.isPlaying();
        rhythm.setPlaying(nextState);
        playRhythmButton.setButtonText(nextState ? "Stop Groove" : "Play Groove");
        playRhythmButton.setColour(juce::TextButton::buttonColourId,
                                   nextState ? juce::Colours::crimson : getLookAndFeel().findColour(juce::TextButton::buttonColourId));
        repaint();
    };
    addAndMakeVisible(playRhythmButton);

    bpmSlider.setRange(50, 180, 1);
    bpmSlider.setValue(95);
    bpmSlider.setTextValueSuffix(" BPM");
    bpmSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    bpmSlider.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 75, 28);
    bpmSlider.onValueChange = [this] {
        rhythm.setBpm(static_cast<int>(bpmSlider.getValue()));
    };
    addAndMakeVisible(bpmSlider);

        // 4. Tuner On/Off Toggle
    tunerToggleButton.setColour(juce::TextButton::buttonColourId, juce::Colour::fromRGB(39, 174, 96));
    tunerToggleButton.onClick = [this] {
        bool nextState = !tunerEnabled.load();
        tunerEnabled.store(nextState);
        tunerToggleButton.setButtonText(nextState ? "Tuner: ON" : "Tuner: OFF");
        tunerToggleButton.setColour(juce::TextButton::buttonColourId,
                                    nextState ? juce::Colour::fromRGB(39, 174, 96) : juce::Colour::fromRGB(75, 80, 90));
        repaint();
    };
    addAndMakeVisible(tunerToggleButton);


    setSize(1120, 620);
    setAudioChannels(1, 2);
    startTimerHz(30);
}

MainComponent::~MainComponent() {
    stopTimer();
    shutdownAudio();
}

void MainComponent::timerCallback() {
    repaint();
}

void MainComponent::prepareToPlay(int, double sampleRate) {
    synth.prepare(sampleRate);
    tuner.prepare(sampleRate);
    rhythm.prepare(sampleRate);
}

void MainComponent::getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill) {
        if (tunerEnabled.load(std::memory_order_relaxed) && bufferToFill.buffer->getNumChannels() > 0) {
        const auto* inputRead = bufferToFill.buffer->getReadPointer(0, bufferToFill.startSample);
        for (int sample = 0; sample < bufferToFill.numSamples; ++sample) {
            tuner.pushSample(inputRead[sample]);
        }
    }


    bufferToFill.clearActiveBufferRegion();

    auto* leftBuffer = bufferToFill.buffer->getWritePointer(0, bufferToFill.startSample);
    auto* rightBuffer = bufferToFill.buffer->getWritePointer(1, bufferToFill.startSample);

    // Use selected chord, or G Major (index 3) if in Scale Explorer mode
    int activeChordIdx = (selectedChordIndex > 0) ? selectedChordIndex : 3;
    const auto& activeFrets = availableChords[activeChordIdx].frets;

    for (int sample = 0; sample < bufferToFill.numSamples; ++sample) {
        rhythm.processSample(synth, activeFrets);
        float out = synth.getNextSample();
        leftBuffer[sample] = out;
        rightBuffer[sample] = out;
    }
}

void MainComponent::releaseResources() {}

void MainComponent::updateTheorySelection() {
    currentRoot = rootSelector.getText().toStdString();
    currentScale = scaleSelector.getText().toStdString();
    chordSelector.setSelectedId(1, juce::dontSendNotification);
    selectedChordIndex = 0;
    repaint();
}

void MainComponent::updateChordSelection() {
    selectedChordIndex = chordSelector.getSelectedId() - 1;
    if (selectedChordIndex > 0 && !rhythm.isPlaying()) {
        synth.strumChord(availableChords[selectedChordIndex].frets, true);
    }
    repaint();
}

void MainComponent::resized() {
    auto tunerToggleArea = getLocalBounds().reduced(20).removeFromTop(42).removeFromRight(95);
    tunerToggleButton.setBounds(tunerToggleArea);

    auto area = getLocalBounds().reduced(20);
    auto topBar = area.removeFromTop(42);
    rootSelector.setBounds(topBar.removeFromLeft(85));
    topBar.removeFromLeft(8);
    scaleSelector.setBounds(topBar.removeFromLeft(165));
    topBar.removeFromLeft(15);
    chordSelector.setBounds(topBar.removeFromLeft(165));
    topBar.removeFromLeft(8);
    strumButton.setBounds(topBar.removeFromLeft(105));

    // Rhythm Instructor Bar at the bottom
    auto bottomPanel = area.removeFromBottom(145);
    auto rhythmControls = bottomPanel.removeFromTop(36);
    rhythmSelector.setBounds(rhythmControls.removeFromLeft(340));
    rhythmControls.removeFromLeft(12);
    playRhythmButton.setBounds(rhythmControls.removeFromLeft(120));
    rhythmControls.removeFromLeft(15);
    bpmSlider.setBounds(rhythmControls.removeFromLeft(240));
}

void MainComponent::mouseDown(const juce::MouseEvent& event) {
    auto area = getLocalBounds().reduced(20);
    area.removeFromTop(58);
    area.removeFromBottom(160);
    if (!area.contains(event.getPosition())) return;

    int numFrets = 12;
    int numStrings = 6;
    float fretWidth = area.getWidth() / static_cast<float>(numFrets + 1);
    float stringSpacing = area.getHeight() / static_cast<float>(numStrings + 1);

    int clickedFret = static_cast<int>((event.x - area.getX()) / fretWidth);
    int clickedString = static_cast<int>(std::round((event.y - area.getY()) / stringSpacing));

    if (clickedFret >= 0 && clickedFret <= numFrets && clickedString >= 1 && clickedString <= numStrings) {
        int synthStringIdx = 6 - clickedString;
        float freq = GuitarSynth::getFrequencyHz(synthStringIdx, clickedFret);
        synth.pluckString(synthStringIdx, freq);
    }
}

void MainComponent::paint(juce::Graphics& g) {
    g.fillAll(juce::Colour::fromRGB(24, 26, 31));
            // --- 1. GuitarTuna-Style Chromatic Tuner (Top-Right) ---
    auto topRightArea = getLocalBounds().reduced(20).removeFromTop(42);
    topRightArea.removeFromRight(105); // Leave space for Tuner ON/OFF button
    auto tunerBox = topRightArea.removeFromRight(360);

    g.setColour(juce::Colour::fromRGB(35, 39, 46));
    g.fillRoundedRectangle(tunerBox.toFloat(), 8.0f);

    if (!tunerEnabled.load()) {
        g.setColour(juce::Colours::grey);
        g.setFont(14.0f);
        g.drawText("Tuner Muted (Practice Mode)", tunerBox, juce::Justification::centred);
    } else {
        TunerReading reading = tuner.getLatestReading();
        if (reading.isSignalDetected) {
            bool inTune = std::abs(reading.centsOff) <= 5.0f;
            bool isFlat = reading.centsOff < -5.0f;

            g.setColour(inTune ? juce::Colours::limegreen : juce::Colours::orange);
            g.setFont(juce::FontOptions(20.0f, juce::Font::bold));
            g.drawText(reading.noteName, tunerBox.removeFromLeft(65), juce::Justification::centred);

            juce::String instruction = inTune ? "IN TUNE" : (isFlat ? "Too Low -> Tune Up" : "Too High -> Tune Down");
            juce::Colour statusColour = inTune ? juce::Colours::limegreen
                                               : (isFlat ? juce::Colour::fromRGB(242, 153, 74) : juce::Colour::fromRGB(235, 87, 87));

            g.setColour(statusColour);
            g.setFont(juce::FontOptions(14.5f, juce::Font::bold));
            g.drawText(instruction, tunerBox.removeFromLeft(165), juce::Justification::centredLeft);

            auto meterArea = tunerBox.reduced(8, 6);
            float centerX = meterArea.getCentreX();
            float normOffset = std::clamp(reading.centsOff / 50.0f, -1.0f, 1.0f);
            float needleX = centerX + normOffset * (meterArea.getWidth() * 0.45f);

            g.setColour(juce::Colours::limegreen.withAlpha(0.5f));
            g.drawLine(centerX, (float)meterArea.getY(), centerX, (float)meterArea.getBottom(), 3.0f);
            g.setColour(statusColour);
            g.fillEllipse(needleX - 7.0f, (float)meterArea.getCentreY() - 7.0f, 14.0f, 14.0f);
        } else {
            g.setColour(juce::Colours::grey);
            g.setFont(14.0f);
            g.drawText("Tuner: Pluck one open string...", tunerBox, juce::Justification::centred);
        }
    }


    // --- 2. Rosewood Fretboard (Middle) ---
    auto fullBounds = getLocalBounds().reduced(20);
    auto bottomPanel = fullBounds.removeFromBottom(145);
    auto boardArea = fullBounds;
    boardArea.removeFromTop(58);
    boardArea.removeFromBottom(15);

    g.setColour(juce::Colour::fromRGB(58, 42, 33));
    g.fillRoundedRectangle(boardArea.toFloat(), 8.0f);

    int numFrets = 12;
    int numStrings = 6;
    float fretWidth = boardArea.getWidth() / static_cast<float>(numFrets + 1);
    float stringSpacing = boardArea.getHeight() / static_cast<float>(numStrings + 1);

    g.setColour(juce::Colours::silver.withAlpha(0.6f));
    for (int f = 0; f <= numFrets; ++f) {
        float x = boardArea.getX() + (f + 1) * fretWidth;
        g.drawLine(x, (float)boardArea.getY(), x, (float)boardArea.getBottom(), f == 0 ? 5.0f : 2.0f);
    }

    for (int s = 1; s <= numStrings; ++s) {
        float y = boardArea.getY() + s * stringSpacing;
        g.setColour(juce::Colours::lightgrey.withAlpha(0.7f));
        g.drawLine((float)boardArea.getX(), y, (float)boardArea.getRight(), y, 1.0f + (s * 0.35f));
    }

    if (selectedChordIndex > 0) {
        const auto& frets = availableChords[selectedChordIndex].frets;
        for (int synthIdx = 0; synthIdx < 6; ++synthIdx) {
            int guiString = 6 - synthIdx;
            float y = boardArea.getY() + guiString * stringSpacing;
            int fret = frets[synthIdx];

            if (fret == -1) {
                float cx = boardArea.getX() + 0.5f * fretWidth;
                g.setColour(juce::Colours::red);
                g.setFont(18.0f);
                g.drawText("X", (int)(cx - 14), (int)(y - 14), 28, 28, juce::Justification::centred);
            } else {
                float cx = boardArea.getX() + (fret + 0.5f) * fretWidth;
                std::string note = fretboard.getNoteAt(guiString, fret);
                g.setColour(juce::Colour::fromRGB(39, 174, 96));
                g.fillEllipse(cx - 15.0f, y - 15.0f, 30.0f, 30.0f);
                g.setColour(juce::Colours::white);
                g.setFont(13.0f);
                g.drawText(note, (int)(cx - 15), (int)(y - 15), 30, 30, juce::Justification::centred);
            }
        }
    } else {
        auto scaleNotesOpt = theory.getScaleNotes(currentRoot, currentScale);
        std::unordered_set<std::string> activeNotes;
        if (scaleNotesOpt) activeNotes = theory.getActiveNoteSet(*scaleNotesOpt);

        for (int s = 1; s <= numStrings; ++s) {
            float y = boardArea.getY() + s * stringSpacing;
            for (int f = 0; f <= numFrets; ++f) {
                std::string note = fretboard.getNoteAt(s, f);
                if (activeNotes.count(note)) {
                    float cx = boardArea.getX() + (f + 0.5f) * fretWidth;
                    bool isRoot = (note == currentRoot);

                    g.setColour(isRoot ? juce::Colour::fromRGB(235, 87, 87) : juce::Colour::fromRGB(45, 156, 219));
                    g.fillEllipse(cx - 14.0f, y - 14.0f, 28.0f, 28.0f);
                    g.setColour(juce::Colours::white);
                    g.setFont(13.0f);
                    g.drawText(note, (int)(cx - 14), (int)(y - 14), 28, 28, juce::Justification::centred);
                }
            }
        }
    }

    // --- 3. Rhythm & Human Guitar Instructor Panel (Bottom) ---
    bottomPanel.removeFromTop(44); // Space for controls row
    g.setColour(juce::Colour::fromRGB(32, 36, 44));
    g.fillRoundedRectangle(bottomPanel.toFloat(), 8.0f);

    const auto& pattern = rhythm.getCurrentPattern();
    int activeStep = rhythm.getCurrentStep();

    // Left Half: 8-Step Animated Strumming Beat Boxes (1 & 2 & 3 & 4 &)
    auto beatGrid = bottomPanel.removeFromLeft(460).reduced(10, 8);
    const std::array<std::string, 8> countLabels = { "1", "&", "2", "&", "3", "&", "4", "&" };
    int cellW = beatGrid.getWidth() / 8;

    for (int i = 0; i < 8; ++i) {
        auto cell = beatGrid.removeFromLeft(cellW).reduced(3);
        bool isCurrent = (i == activeStep);

        g.setColour(isCurrent ? juce::Colour::fromRGB(45, 156, 219) : juce::Colour::fromRGB(48, 53, 64));
        g.fillRoundedRectangle(cell.toFloat(), 6.0f);

        // Beat Count ("1", "&", "2"...)
        g.setColour(isCurrent ? juce::Colours::white : juce::Colours::lightgrey);
        g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
        g.drawText(countLabels[i], cell.removeFromTop(22), juce::Justification::centred);

        // Strum Action ("DOWN", "UP", "CHUCK", or "-")
        StrumAction act = pattern.steps[i];
        juce::String sym = (act == StrumAction::Down) ? "DOWN"
                         : (act == StrumAction::Up)   ? "UP"
                         : (act == StrumAction::Mute) ? "MUTE"
                                                      : "-";

        juce::Colour actCol = (act == StrumAction::Down) ? juce::Colour::fromRGB(242, 153, 74)
                            : (act == StrumAction::Up)   ? juce::Colour::fromRGB(86, 204, 242)
                            : (act == StrumAction::Mute) ? juce::Colour::fromRGB(235, 87, 87)
                                                         : juce::Colours::grey;

        g.setColour(isCurrent ? juce::Colours::white : actCol);
        g.setFont(juce::FontOptions(12.5f, juce::Font::bold));
        g.drawText(sym, cell, juce::Justification::centred);
    }

    // Right Half: Human Guitar Instructor Coaching Box
    auto coachArea = bottomPanel.reduced(12, 8);
    g.setColour(juce::Colour::fromRGB(242, 201, 76)); // Warm gold instructor header
    g.setFont(juce::FontOptions(14.0f, juce::Font::bold));
    g.drawText("HUMAN GUITAR INSTRUCTOR", coachArea.removeFromTop(22), juce::Justification::centredLeft);

    g.setColour(juce::Colours::white.withAlpha(0.9f));
    g.setFont(13.5f);
    g.drawFittedText(pattern.instructorTip, coachArea, juce::Justification::topLeft, 3);
}
