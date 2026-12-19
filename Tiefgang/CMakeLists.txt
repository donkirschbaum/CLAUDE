cmake_minimum_required(VERSION 3.22)
project(Tiefgang VERSION 1.0.0 LANGUAGES C CXX)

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

if(NOT DEFINED TG_FORMATS)
  set(TG_FORMATS AU VST3 Standalone)
endif()

juce_add_plugin(Tiefgang
  COMPANY_NAME "donkirschbaum"
  BUNDLE_ID com.donkirschbaum.tiefgang
  PLUGIN_MANUFACTURER_CODE Dnkb
  PLUGIN_CODE Tfgg
  FORMATS ${TG_FORMATS}
  PRODUCT_NAME "TIEFGANG"
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT TRUE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE
  COPY_PLUGIN_AFTER_BUILD FALSE
  NEEDS_WEB_BROWSER TRUE
  AU_MAIN_TYPE kAudioUnitType_MusicDevice
  VST3_CATEGORIES Instrument Synth)

juce_add_binary_data(TiefgangWeb SOURCES Web/index.html)
if(NOT MSVC)
  set_source_files_properties(Source/PluginProcessor.cpp PROPERTIES COMPILE_OPTIONS "-O3;-ffast-math;-fno-finite-math-only")
endif()

target_sources(Tiefgang PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_include_directories(Tiefgang PRIVATE Source)
target_compile_definitions(Tiefgang PUBLIC
  JUCE_WEB_BROWSER=1 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Tiefgang
  PRIVATE juce::juce_audio_utils juce::juce_gui_extra TiefgangWeb
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

# Optional: Test der Plugin-Hülle (-DTG_TESTS=ON)
if(TG_TESTS)
  juce_add_console_app(TiefgangTest PRODUCT_NAME "TiefgangTest" NEEDS_WEB_BROWSER TRUE)
  target_sources(TiefgangTest PRIVATE Tests/PluginTest.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
  target_include_directories(TiefgangTest PRIVATE Source)
  target_compile_definitions(TiefgangTest PRIVATE JUCE_WEB_BROWSER=1 JUCE_USE_CURL=0 JucePlugin_Name="TIEFGANG")
  target_link_libraries(TiefgangTest PRIVATE juce::juce_audio_utils juce::juce_gui_extra TiefgangWeb juce::juce_recommended_config_flags)
endif()
