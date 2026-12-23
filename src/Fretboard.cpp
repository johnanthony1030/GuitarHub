#include "Fretboard.h"
#include <iostream>
#include <algorithm>
#include <stdexcept>

Fretboard::Fretboard(std::vector<std::string> customTuning) : tuning(std::move(customTuning)) {}

std::string Fretboard::getNoteAt(int stringNumber, int fret) const {
    if (stringNumber < 1 || stringNumber > tuning.size() || fret < 0) {
        throw std::out_of_range("Invalid string or fret number.");
    }

    std::string openNote = tuning[tuning.size() - stringNumber];
    
    auto it = std::find(chromaticScale.begin(), chromaticScale.end(), openNote);
    if (it == chromaticScale.end()) return "Unknown";

    int openIndex = static_cast<int>(std::distance(chromaticScale.begin(), it));

    int targetIndex = (openIndex + fret) % chromaticScale.size();

    return chromaticScale[targetIndex];
}

void Fretboard::displayFretboard(int maxFrets) const {
    for (int s = 1; s <= tuning.size(); ++s) {
        std::cout << "String " << s << " (" << getNoteAt(s, 0) << "): ";
        for (int f = 1; f <= maxFrets; ++f) {
            std::cout << getNoteAt(s, f) << "\t";
        }
        std::cout << "\n";
    }
}

void Fretboard::displayHighlightedFretboard(const std::unordered_set<std::string>& targetNotes, const std::string& rootNote, int maxFrets) const {
    for (int s = 1; s <= tuning.size(); ++s) {
        std::cout << "String " << s << " (" << getNoteAt(s, 0) << "): ";
        for (int f = 1; f <= maxFrets; ++f) {
            std::string note = getNoteAt(s, f);
            if (note == rootNote) {
                std::cout << "[" << note << "]\t"; // Brackets highlight the Root note
            } else if (targetNotes.count(note)) {
                std::cout << note << "\t";          // Show scale/chord tone
            } else {
                std::cout << "-\t";                 // Mute non-scale notes
            }
        }
        std::cout << "\n";
    }
}
