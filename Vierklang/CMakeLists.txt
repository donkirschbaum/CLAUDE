cmake_minimum_required(VERSION 3.22)
project(Vierklang VERSION 1.7.0 LANGUAGES C CXX)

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

if(NOT DEFINED VK_FORMATS)
  set(VK_FORMATS AU VST3 Standalone)
endif()

juce_add_plugin(Vierklang
  COMPANY_NAME "donkirschbaum"
  BUNDLE_ID com.donkirschbaum.vierklang
  PLUGIN_MANUFACTURER_CODE Dnkb
  PLUGIN_CODE Vrkl
  FORMATS ${VK_FORMATS}
  PRODUCT_NAME "VIERKLANG"
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE
  AU_MAIN_TYPE kAudioUnitType_MusicDevice
  VST3_CATEGORIES Instrument Synth)

target_sources(Vierklang PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_include_directories(Vierklang PRIVATE Source)
if(MSVC)
  target_compile_options(Vierklang PRIVATE /utf-8 /bigobj)
endif()
target_compile_definitions(Vierklang PUBLIC
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Vierklang
  PRIVATE juce::juce_audio_utils
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

# Optional: Plugin-Test mit Screenshot (-DVK_TESTS=ON)
if(VK_TESTS)
  juce_add_console_app(VierklangTest PRODUCT_NAME "VierklangTest")
  target_sources(VierklangTest PRIVATE Tests/PluginTest.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
  target_include_directories(VierklangTest PRIVATE Source)
  if(MSVC)
    target_compile_options(VierklangTest PRIVATE /utf-8 /bigobj)
  endif()
  target_compile_definitions(VierklangTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1 JucePlugin_Name="VIERKLANG")
  target_link_libraries(VierklangTest PRIVATE juce::juce_audio_utils juce::juce_recommended_config_flags)
endif()
