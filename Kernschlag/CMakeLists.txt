cmake_minimum_required(VERSION 3.22)
project(Kernschlag VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Lokale JUCE-Kopie optional über -DJUCE_DIR=/pfad/zu/JUCE, sonst automatisch laden
if(DEFINED JUCE_DIR)
  add_subdirectory(${JUCE_DIR} juce)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.12
    GIT_SHALLOW ON)
  FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(Kernschlag
  COMPANY_NAME "donkirschbaum"
  BUNDLE_ID com.donkirschbaum.kernschlag
  PLUGIN_MANUFACTURER_CODE Dnkb
  PLUGIN_CODE Krn8
  FORMATS AU VST3 Standalone
  PRODUCT_NAME "KERNSCHLAG"
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE
  NEEDS_WEB_BROWSER TRUE
  AU_MAIN_TYPE kAudioUnitType_MusicDevice
  VST3_CATEGORIES Instrument Drum)

juce_add_binary_data(KernschlagWeb SOURCES Web/index.html)
target_sources(Kernschlag PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_include_directories(Kernschlag PRIVATE Source)
target_compile_definitions(Kernschlag PUBLIC
  JUCE_WEB_BROWSER=1 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Kernschlag
  PRIVATE juce::juce_audio_utils juce::juce_gui_extra KernschlagWeb
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

# Test der Plugin-Hülle (-DKS_TESTS=ON)
if(KS_TESTS)
  juce_add_console_app(KernschlagTest PRODUCT_NAME "KernschlagTest" NEEDS_WEB_BROWSER TRUE)
  target_sources(KernschlagTest PRIVATE Tests/PluginTest.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
  target_include_directories(KernschlagTest PRIVATE Source)
  target_compile_definitions(KernschlagTest PRIVATE JUCE_WEB_BROWSER=1 JUCE_USE_CURL=0 JucePlugin_Name="KERNSCHLAG")
  target_link_libraries(KernschlagTest PRIVATE juce::juce_audio_utils juce::juce_gui_extra KernschlagWeb juce::juce_recommended_config_flags)
endif()
