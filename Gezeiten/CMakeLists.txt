cmake_minimum_required(VERSION 3.22)

set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>" CACHE STRING "")

project(Gezeiten VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
    add_compile_options(/utf-8)
endif()

if(DEFINED JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.9
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_binary_data(GezeitenFonts SOURCES Fonts/Familjen500.ttf Fonts/Familjen700.ttf)

set(GZ_SOURCES Source/PluginProcessor.cpp Source/PluginEditor.cpp)
set(GZ_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND GZ_FORMATS AU)
endif()

juce_add_plugin(Gezeiten
    COMPANY_NAME "donkirschbaum"
    BUNDLE_ID "com.donkirschbaum.gezeiten"
    PLUGIN_MANUFACTURER_CODE Dnkb
    PLUGIN_CODE Gzet
    FORMATS ${GZ_FORMATS}
    PRODUCT_NAME "GEZEITEN"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    AU_MAIN_TYPE kAudioUnitType_MusicEffect
    VST3_CATEGORIES Fx Filter
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "GEZEITEN filtert das Signal deines Audioeingangs.")
target_sources(Gezeiten PRIVATE ${GZ_SOURCES})
target_include_directories(Gezeiten PRIVATE Source)
target_compile_definitions(Gezeiten PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Gezeiten
    PRIVATE juce::juce_audio_utils GezeitenFonts
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

option(GZ_TESTS "Headless-Plugintest bauen" OFF)
if(GZ_TESTS)
    juce_add_console_app(GezeitenTest PRODUCT_NAME "GezeitenTest")
    target_sources(GezeitenTest PRIVATE Tests/PluginTest.cpp ${GZ_SOURCES})
    target_include_directories(GezeitenTest PRIVATE Source)
    target_compile_definitions(GezeitenTest PRIVATE JucePlugin_Name="GEZEITEN" JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(GezeitenTest PRIVATE juce::juce_audio_utils GezeitenFonts juce::juce_recommended_config_flags)
endif()
