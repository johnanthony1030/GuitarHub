#pragma once
#include <string>
#include <vector>
#include <map>
#include <unordered_set>
#include <optional>
#include <array>

struct ChordVoicing {
    std::string name;
    std::array<int, 6> frets; // Low E (index 0) to High E (index 5); -1 = Muted (X)
};

struct ScaleDefinition {
    std::string name;
    std::vector<int> intervals; // Semitone steps from the root note
};

class MusicTheory {
private:
    const std::vector<std::string> chromaticScale = {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
    };

    // Lookup dictionaries for scales and chords
    std::map<std::string, std::vector<int>> scaleFormulas;
    std::map<std::string, std::vector<int>> chordFormulas;

    int getNoteIndex(const std::string& note) const;

public:
    MusicTheory();

    // Generate all notes in a given scale (e.g., Root = "A", Scale = "Minor Pentatonic")
    std::optional<std::vector<std::string>> getScaleNotes(const std::string& root, const std::string& scaleName) const;

    // Generate all notes in a chord (e.g., Root = "C", Chord = "Maj7")
    std::optional<std::vector<std::string>> getChordNotes(const std::string& root, const std::string& chordName) const;

    // Returns a fast-lookup set of active notes for highlighting on the fretboard
    std::unordered_set<std::string> getActiveNoteSet(const std::vector<std::string>& notes) const;

    std::vector<ChordVoicing> getStandardChords() const;
};
