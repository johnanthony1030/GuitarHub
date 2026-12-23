cmake_minimum_required(VERSION 3.22)
project(GuitarHub VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# Use the local JUCE folder we just cloned
add_subdirectory(JUCE)

# Create a native Desktop GUI App
juce_add_gui_app(GuitarHub
    PRODUCT_NAME "GuitarHub"
)

# Add our existing core C++ files + new UI files
target_sources(GuitarHub PRIVATE
    src/main.cpp
    src/Fretboard.cpp
    src/MusicTheory.cpp
    src/MainComponent.cpp
    src/GuitarSynth.cpp
    src/TunerEngine.cpp
    src/RhythmEngine.cpp
)

target_include_directories(GuitarHub PRIVATE include)

# Link JUCE's GUI, Audio, and DSP modules
target_link_libraries(GuitarHub PRIVATE
    juce::juce_gui_extra
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
