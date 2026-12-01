cmake_minimum_required(VERSION 3.22)
project(Ritmo VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Lokale JUCE-Kopie optional über -DJUCE_DIR=/pfad/zu/JUCE, sonst automatisch laden
if(DEFINED JUCE_DIR)
  add_subdirectory(${JUCE_DIR} juce)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW ON)
  FetchContent_MakeAvailable(JUCE)
endif()

if(NOT DEFINED RITMO_FORMATS)
  set(RITMO_FORMATS AU VST3 Standalone)
endif()

juce_add_plugin(Ritmo
  COMPANY_NAME "donkirschbaum"
  BUNDLE_ID com.donkirschbaum.ritmo
  PLUGIN_MANUFACTURER_CODE Dnkb
  PLUGIN_CODE Rtmo
  FORMATS ${RITMO_FORMATS}
  PRODUCT_NAME "Ritmo"
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE
  NEEDS_WEB_BROWSER TRUE
  COPY_PLUGIN_AFTER_BUILD FALSE
  AU_MAIN_TYPE kAudioUnitType_MusicDevice
  VST3_CATEGORIES Instrument Drum)

juce_add_binary_data(RitmoData SOURCES Resources/index.html)

target_sources(Ritmo PRIVATE
  Source/PluginProcessor.cpp
  Source/PluginEditor.cpp
  Source/RitmoEngine.cpp)

target_include_directories(Ritmo PRIVATE Source)

target_compile_definitions(Ritmo PUBLIC
  JUCE_WEB_BROWSER=1
  JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(Ritmo
  PRIVATE RitmoData juce::juce_audio_utils juce::juce_gui_extra
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)
