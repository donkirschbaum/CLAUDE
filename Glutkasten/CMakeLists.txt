cmake_minimum_required(VERSION 3.22)
project(Glutkasten VERSION 1.0.0 LANGUAGES C CXX)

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

if(NOT DEFINED GK_FORMATS)
  set(GK_FORMATS AU VST3 Standalone)
endif()

juce_add_plugin(Glutkasten
  COMPANY_NAME "donkirschbaum"
  BUNDLE_ID com.donkirschbaum.glutkasten
  PLUGIN_MANUFACTURER_CODE Dnkb
  PLUGIN_CODE Glut
  FORMATS ${GK_FORMATS}
  PRODUCT_NAME "GLUTKASTEN"
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE
  COPY_PLUGIN_AFTER_BUILD FALSE
  NEEDS_WEB_BROWSER TRUE
  AU_MAIN_TYPE kAudioUnitType_MusicDevice
  VST3_CATEGORIES Instrument Synth)

juce_add_binary_data(GlutWeb SOURCES Web/index.html)

target_sources(Glutkasten PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_include_directories(Glutkasten PRIVATE Source)
target_compile_definitions(Glutkasten PUBLIC
  JUCE_WEB_BROWSER=1 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Glutkasten
  PRIVATE juce::juce_audio_utils juce::juce_gui_extra GlutWeb
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

# Optional: Test der Plugin-Hülle (-DGK_TESTS=ON)
if(GK_TESTS)
  juce_add_console_app(GlutTest PRODUCT_NAME "GlutTest" NEEDS_WEB_BROWSER TRUE)
  target_sources(GlutTest PRIVATE Tests/PluginTest.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
  target_include_directories(GlutTest PRIVATE Source)
  target_compile_definitions(GlutTest PRIVATE JUCE_WEB_BROWSER=1 JUCE_USE_CURL=0 JucePlugin_Name="GLUTKASTEN")
  target_link_libraries(GlutTest PRIVATE juce::juce_audio_utils juce::juce_gui_extra GlutWeb juce::juce_recommended_config_flags)
endif()
