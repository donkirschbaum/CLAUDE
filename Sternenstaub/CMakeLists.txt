cmake_minimum_required(VERSION 3.22)

set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")

project(Sternenstaub VERSION 1.0.0 LANGUAGES C CXX)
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

set(ST_SOURCES Source/PluginProcessor.cpp Source/PluginEditor.cpp)
set(ST_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND ST_FORMATS AU)
endif()

juce_add_plugin(Sternenstaub
    COMPANY_NAME "donkirschbaum"
    BUNDLE_ID "com.donkirschbaum.sternenstaub"
    PLUGIN_MANUFACTURER_CODE Dnkb
    PLUGIN_CODE Stst
    FORMATS ${ST_FORMATS}
    PRODUCT_NAME "Sternenstaub"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    AU_MAIN_TYPE kAudioUnitType_Effect
    VST3_CATEGORIES Fx Delay
    MICROPHONE_PERMISSION_ENABLED TRUE)
target_sources(Sternenstaub PRIVATE ${ST_SOURCES})
target_include_directories(Sternenstaub PRIVATE Source)
target_compile_definitions(Sternenstaub PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Sternenstaub
    PRIVATE juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

option(ST_BUILD_TESTS "Headless-Plugintest bauen" OFF)
if(ST_BUILD_TESTS)
    juce_add_console_app(SternenstaubTest PRODUCT_NAME "SternenstaubTest")
    target_sources(SternenstaubTest PRIVATE Tests/PluginTest.cpp ${ST_SOURCES})
    target_include_directories(SternenstaubTest PRIVATE Source)
    target_compile_definitions(SternenstaubTest PRIVATE JucePlugin_Name="Sternenstaub" JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(SternenstaubTest PRIVATE juce::juce_audio_utils juce::juce_recommended_config_flags)
endif()
