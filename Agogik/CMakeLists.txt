cmake_minimum_required(VERSION 3.22)

# Universal binary (Apple Silicon + Intel) on macOS
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")

project(Agogik VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE: use -DJUCE_DIR=/path/to/JUCE for a local copy, otherwise it is downloaded.
if(DEFINED JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

set(AG_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

if(APPLE)
    set(AG_FORMATS AU VST3 Standalone)
else()
    set(AG_FORMATS VST3 Standalone)
endif()

function(ag_common target)
    target_sources(${target} PRIVATE ${AG_SOURCES})
    target_include_directories(${target} PRIVATE Source)
    target_compile_definitions(${target} PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0)
    target_link_libraries(${target}
        PRIVATE juce::juce_audio_utils
        PUBLIC  juce::juce_recommended_config_flags
                juce::juce_recommended_lto_flags
                juce::juce_recommended_warning_flags)
endfunction()

# --- 1) Instrument: built-in synth + MIDI out (works in every DAW)
if(MSVC)
    add_compile_options(/utf-8)   # source files contain umlauts
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")   # no VC++ redistributable needed
endif()

juce_add_plugin(Agogik
    COMPANY_NAME "donkirschbaum"
    BUNDLE_ID "com.donkirschbaum.agogik"
    PLUGIN_MANUFACTURER_CODE Dnkb
    PLUGIN_CODE Agk1
    FORMATS ${AG_FORMATS}
    PRODUCT_NAME "Agogik"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    VST3_CATEGORIES Instrument Generator)
ag_common(Agogik)
target_compile_definitions(Agogik PUBLIC AGOGIK_MIDI_FX=0)

# --- 2) Pure MIDI effect (Logic Pro "MIDI FX" slot) – drives any instrument
if(APPLE)
    juce_add_plugin(AgogikMIDI
        COMPANY_NAME "donkirschbaum"
        BUNDLE_ID "com.donkirschbaum.agogikmidi"
        PLUGIN_MANUFACTURER_CODE Dnkb
        PLUGIN_CODE Agk2
        FORMATS AU
        PRODUCT_NAME "Agogik MIDI"
        IS_SYNTH FALSE
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT TRUE
        IS_MIDI_EFFECT TRUE
        COPY_PLUGIN_AFTER_BUILD TRUE
        AU_MAIN_TYPE kAudioUnitType_MIDIProcessor)
    ag_common(AgogikMIDI)
    target_compile_definitions(AgogikMIDI PUBLIC AGOGIK_MIDI_FX=1)
endif()

# --- optional headless test (cmake -DAG_BUILD_TESTS=ON)
option(AG_BUILD_TESTS "Build headless plugin test" OFF)
if(AG_BUILD_TESTS)
    juce_add_console_app(AgogikTest PRODUCT_NAME "AgogikTest")
    target_sources(AgogikTest PRIVATE Tests/PluginTest.cpp ${AG_SOURCES})
    target_include_directories(AgogikTest PRIVATE Source)
    target_compile_definitions(AgogikTest PRIVATE JucePlugin_Name="Agogik" AGOGIK_MIDI_FX=0
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(AgogikTest PRIVATE juce::juce_audio_utils juce::juce_audio_formats
        juce::juce_recommended_config_flags)

endif()
