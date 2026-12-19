cmake_minimum_required(VERSION 3.22)

set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")

project(Traube VERSION 1.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE: -DJUCE_DIR=/pfad/zu/JUCE für eine lokale Kopie, sonst wird es geladen.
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

set(TR_SOURCES Source/PluginProcessor.cpp Source/PluginEditor.cpp)
set(TR_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND TR_FORMATS AU)
endif()

juce_add_plugin(Traube
    COMPANY_NAME "donkirschbaum"
    BUNDLE_ID "com.donkirschbaum.traube"
    PLUGIN_MANUFACTURER_CODE Dnkb
    PLUGIN_CODE Trbe
    FORMATS ${TR_FORMATS}
    PRODUCT_NAME "Traube"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    VST3_CATEGORIES Instrument Generator)
target_sources(Traube PRIVATE ${TR_SOURCES})
target_include_directories(Traube PRIVATE Source)
target_compile_definitions(Traube PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Traube
    PRIVATE juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

option(TR_BUILD_TESTS "Headless-Plugintest bauen" OFF)
if(TR_BUILD_TESTS)
    juce_add_console_app(TraubeTest PRODUCT_NAME "TraubeTest")
    target_sources(TraubeTest PRIVATE Tests/PluginTest.cpp ${TR_SOURCES})
    target_include_directories(TraubeTest PRIVATE Source)
    target_compile_definitions(TraubeTest PRIVATE JucePlugin_Name="Traube" JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(TraubeTest PRIVATE juce::juce_audio_utils juce::juce_audio_formats juce::juce_recommended_config_flags)
endif()
