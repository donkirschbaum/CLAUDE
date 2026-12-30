cmake_minimum_required(VERSION 3.22)

# Universal binary (Apple Silicon + Intel) on macOS
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")

project(Contrapunkt VERSION 1.0.0 LANGUAGES C CXX)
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

set(CP_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

if(APPLE)
    set(CP_FORMATS AU VST3 Standalone)
    set(CP_COPY TRUE)
else()
    set(CP_FORMATS VST3 Standalone)
    set(CP_COPY FALSE)   # Windows: Install.bat copies it (needs admin rights)
endif()

function(cp_common target)
    target_sources(${target} PRIVATE ${CP_SOURCES})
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
juce_add_plugin(Contrapunkt
    COMPANY_NAME "donkirschbaum"
    BUNDLE_ID "com.donkirschbaum.contrapunkt"
    PLUGIN_MANUFACTURER_CODE Dnkb
    PLUGIN_CODE Cpk1
    FORMATS ${CP_FORMATS}
    PRODUCT_NAME "Contrapunkt"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD ${CP_COPY}
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    VST3_CATEGORIES Instrument Generator)
cp_common(Contrapunkt)
target_compile_definitions(Contrapunkt PUBLIC CONTRAPUNKT_MIDI_FX=0)

# --- 2) Pure MIDI effect (Logic Pro "MIDI FX" slot) – drives any instrument
if(APPLE)
    juce_add_plugin(ContrapunktMIDI
        COMPANY_NAME "donkirschbaum"
        BUNDLE_ID "com.donkirschbaum.contrapunktmidi"
        PLUGIN_MANUFACTURER_CODE Dnkb
        PLUGIN_CODE Cpk2
        FORMATS AU
        PRODUCT_NAME "Contrapunkt MIDI"
        IS_SYNTH FALSE
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT TRUE
        IS_MIDI_EFFECT TRUE
        COPY_PLUGIN_AFTER_BUILD ${CP_COPY}
        AU_MAIN_TYPE kAudioUnitType_MIDIProcessor)
    cp_common(ContrapunktMIDI)
    target_compile_definitions(ContrapunktMIDI PUBLIC CONTRAPUNKT_MIDI_FX=1)
endif()

# --- optional headless test (cmake -DCP_BUILD_TESTS=ON)
option(CP_BUILD_TESTS "Build headless plugin test" OFF)
if(CP_BUILD_TESTS)
    juce_add_console_app(ContrapunktTest PRODUCT_NAME "ContrapunktTest")
    target_sources(ContrapunktTest PRIVATE Tests/PluginTest.cpp ${CP_SOURCES})
    target_include_directories(ContrapunktTest PRIVATE Source)
    target_compile_definitions(ContrapunktTest PRIVATE JucePlugin_Name="Contrapunkt" CONTRAPUNKT_MIDI_FX=0
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(ContrapunktTest PRIVATE juce::juce_audio_utils juce::juce_audio_formats
        juce::juce_recommended_config_flags)

    juce_add_console_app(ContrapunktMidiPortTest PRODUCT_NAME "ContrapunktMidiPortTest")
    target_sources(ContrapunktMidiPortTest PRIVATE Tests/MidiPortTest.cpp ${CP_SOURCES})
    target_include_directories(ContrapunktMidiPortTest PRIVATE Source)
    target_compile_definitions(ContrapunktMidiPortTest PRIVATE JucePlugin_Name="Contrapunkt" CONTRAPUNKT_MIDI_FX=0
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(ContrapunktMidiPortTest PRIVATE juce::juce_audio_utils
        juce::juce_recommended_config_flags)
endif()
