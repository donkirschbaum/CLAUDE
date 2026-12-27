cmake_minimum_required(VERSION 3.22)

set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")

project(Pulswerk VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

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

set(PW_SOURCES Source/PluginProcessor.cpp Source/PluginEditor.cpp)
set(PW_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND PW_FORMATS AU)
endif()

juce_add_plugin(Pulswerk
    COMPANY_NAME "donkirschbaum"
    BUNDLE_ID "com.donkirschbaum.pulswerk"
    PLUGIN_MANUFACTURER_CODE Dnkb
    PLUGIN_CODE Plsw
    FORMATS ${PW_FORMATS}
    PRODUCT_NAME "Pulswerk"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    AU_MAIN_TYPE kAudioUnitType_Effect
    VST3_CATEGORIES Fx Modulation
    MICROPHONE_PERMISSION_ENABLED TRUE)
target_sources(Pulswerk PRIVATE ${PW_SOURCES})
target_include_directories(Pulswerk PRIVATE Source)
target_compile_definitions(Pulswerk PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Pulswerk
    PRIVATE juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

option(PW_BUILD_TESTS "Headless-Plugintest bauen" OFF)
if(PW_BUILD_TESTS)
    juce_add_console_app(PulswerkTest PRODUCT_NAME "PulswerkTest")
    target_sources(PulswerkTest PRIVATE Tests/PluginTest.cpp ${PW_SOURCES})
    target_include_directories(PulswerkTest PRIVATE Source)
    target_compile_definitions(PulswerkTest PRIVATE JucePlugin_Name="Pulswerk" JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(PulswerkTest PRIVATE juce::juce_audio_utils juce::juce_recommended_config_flags)
endif()
