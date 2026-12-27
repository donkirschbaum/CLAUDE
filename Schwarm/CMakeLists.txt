cmake_minimum_required(VERSION 3.22)

set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")

project(Schwarm VERSION 1.0.0 LANGUAGES C CXX)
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

set(SW_SOURCES Source/PluginProcessor.cpp Source/PluginEditor.cpp)
set(SW_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND SW_FORMATS AU)
endif()

juce_add_plugin(Schwarm
    COMPANY_NAME "donkirschbaum"
    BUNDLE_ID "com.donkirschbaum.schwarm"
    PLUGIN_MANUFACTURER_CODE Dnkb
    PLUGIN_CODE Schw
    FORMATS ${SW_FORMATS}
    PRODUCT_NAME "Schwarm"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    VST3_CATEGORIES Instrument Synth)
target_sources(Schwarm PRIVATE ${SW_SOURCES})
target_include_directories(Schwarm PRIVATE Source)
target_compile_definitions(Schwarm PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Schwarm
    PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

option(SW_BUILD_TESTS "Headless-Plugintest bauen" OFF)
if(SW_BUILD_TESTS)
    juce_add_console_app(SchwarmTest PRODUCT_NAME "SchwarmTest")
    target_sources(SchwarmTest PRIVATE Tests/PluginTest.cpp ${SW_SOURCES})
    target_include_directories(SchwarmTest PRIVATE Source)
    target_compile_definitions(SchwarmTest PRIVATE JucePlugin_Name="Schwarm" JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(SchwarmTest PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
endif()
