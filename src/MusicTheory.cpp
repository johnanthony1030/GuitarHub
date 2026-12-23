#include "MusicTheory.h"
#include <algorithm>

MusicTheory::MusicTheory() {
    // Standard semitone intervals from root (0)
    scaleFormulas = {
        {"Major",            {0, 2, 4, 5, 7, 9, 11}},
        {"Natural Minor",    {0, 2, 3, 5, 7, 8, 10}},
        {"Minor Pentatonic", {0, 3, 5, 7, 10}},
        {"Major Pentatonic", {0, 2, 4, 7, 9}},
        {"Blues",            {0, 3, 5, 6, 7, 10}},
        {"Dorian",           {0, 2, 3, 5, 7, 9, 10}},
        {"Mixolydian",       {0, 2, 4, 5, 7, 9, 10}}
    };

    chordFormulas = {
        {"Major", {0, 4, 7}},
        {"Minor", {0, 3, 7}},
        {"7",     {0, 4, 7, 10}},
        {"Maj7",  {0, 4, 7, 11}},
        {"Min7",  {0, 3, 7, 10}},
        {"Sus4",  {0, 5, 7}},
        {"Dim",   {0, 3, 6}}
    };
}

int MusicTheory::getNoteIndex(const std::string& note) const {
    auto it = std::find(chromaticScale.begin(), chromaticScale.end(), note);
    if (it == chromaticScale.end()) return -1;
    return static_cast<int>(std::distance(chromaticScale.begin(), it));
}

std::optional<std::vector<std::string>> MusicTheory::getScaleNotes(const std::string& root, const std::string& scaleName) const {
    int rootIdx = getNoteIndex(root);
    auto formulaIt = scaleFormulas.find(scaleName);

    if (rootIdx == -1 || formulaIt == scaleFormulas.end()) {
        return std::nullopt; // Invalid root or scale name
    }

    std::vector<std::string> notes;
    notes.reserve(formulaIt->second.size()); // Pre-allocate memory for performance

    for (int interval : formulaIt->second) {
        notes.push_back(chromaticScale[(rootIdx + interval) % chromaticScale.size()]);
    }
    return notes;
}

std::optional<std::vector<std::string>> MusicTheory::getChordNotes(const std::string& root, const std::string& chordName) const {
    int rootIdx = getNoteIndex(root);
    auto formulaIt = chordFormulas.find(chordName);

    if (rootIdx == -1 || formulaIt == chordFormulas.end()) {
        return std::nullopt;
    }

    std::vector<std::string> notes;
    notes.reserve(formulaIt->second.size());

    for (int interval : formulaIt->second) {
        notes.push_back(chromaticScale[(rootIdx + interval) % chromaticScale.size()]);
    }
    return notes;
}

std::unordered_set<std::string> MusicTheory::getActiveNoteSet(const std::vector<std::string>& notes) const {
    return std::unordered_set<std::string>(notes.begin(), notes.end());
}

std::vector<ChordVoicing> MusicTheory::getStandardChords() const {
    return {
        {"None (Scale Mode)", {-1, -1, -1, -1, -1, -1}},
        {"C Major",           {-1,  3,  2,  0,  1,  0}},
        {"A Minor",           {-1,  0,  2,  2,  1,  0}},
        {"G Major",           { 3,  2,  0,  0,  0,  3}},
        {"E Minor",           { 0,  2,  2,  0,  0,  0}},
        {"D Major",           {-1, -1,  0,  2,  3,  2}},
        {"F Major (Barre)",   { 1,  3,  3,  2,  1,  1}},
        {"A7",                {-1,  0,  2,  0,  2,  0}},
        {"E7",                { 0,  2,  0,  1,  0,  0}},
        {"Cmaj7",             {-1,  3,  2,  0,  0,  0}}
    };
}
