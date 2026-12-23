#pragma once
#include <string>
#include <vector>
#include <unordered_set>

class Fretboard {
private:
    std::vector<std::string> tuning;
    const std::vector<std::string> chromaticScale = {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
    };

public:
    Fretboard(std::vector<std::string> customTuning = {"E", "A", "D", "G", "B", "E"});
    std::string getNoteAt(int stringNumber, int fret) const;
    void displayFretboard(int maxFrets = 12) const;
    void displayHighlightedFretboard(const std::unordered_set<std::string>& targetNotes, const std::string& rootNote = "", int maxFrets = 12) const;
};
