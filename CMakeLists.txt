cmake_minimum_required(VERSION 3.22)

project(LA2ACompressor VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(third_party/JUCE)

juce_add_plugin(LA2ACompressor
    COMPANY_NAME "AntigravityAudio"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Agvy
    PLUGIN_CODE La2a
    FORMATS VST3 Standalone
    PRODUCT_NAME "LA-2A Optical Compressor"
)

target_sources(LA2ACompressor
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
)

target_compile_definitions(LA2ACompressor
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(LA2ACompressor
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# Standalone C++ DSP verification test suite
enable_testing()
add_executable(la2a_dsp_tests Tests/DspTests.cpp)
target_include_directories(la2a_dsp_tests PRIVATE Source)
add_test(NAME LA2ADspTests COMMAND la2a_dsp_tests)
