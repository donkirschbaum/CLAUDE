cmake_minimum_required(VERSION 3.22)
project(Trommel8 VERSION 1.0.0 LANGUAGES C CXX)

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

if(NOT DEFINED T8_FORMATS)
  set(T8_FORMATS AU VST3 Standalone)
endif()

juce_add_plugin(Trommel8
  COMPANY_NAME "donkirschbaum"
  BUNDLE_ID com.donkirschbaum.trommel8
  PLUGIN_MANUFACTURER_CODE Dnkb
  PLUGIN_CODE Trm8
  FORMATS ${T8_FORMATS}
  PRODUCT_NAME "TROMMEL-8"
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE
  AU_MAIN_TYPE kAudioUnitType_MusicDevice
  VST3_CATEGORIES Instrument Drum)

target_sources(Trommel8 PRIVATE
  Source/PluginProcessor.cpp
  Source/PluginEditor.cpp)

target_include_directories(Trommel8 PRIVATE Source)

target_compile_definitions(Trommel8 PUBLIC
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(Trommel8
  PRIVATE juce::juce_audio_utils
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

# Optional: Plugin-Test (cmake -DT8_TESTS=ON)
if(T8_TESTS)
  juce_add_console_app(Trommel8Test PRODUCT_NAME "Trommel8Test")
  target_sources(Trommel8Test PRIVATE Tests/PluginTest.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
  target_include_directories(Trommel8Test PRIVATE Source)
  target_compile_definitions(Trommel8Test PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1)
  target_link_libraries(Trommel8Test PRIVATE juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
endif()
