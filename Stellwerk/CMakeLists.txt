cmake_minimum_required(VERSION 3.22)
project(Stellwerk VERSION 1.0.0 LANGUAGES C CXX)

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

if(NOT DEFINED SW_FORMATS)
  set(SW_FORMATS AU VST3 Standalone)
endif()

juce_add_plugin(Stellwerk
  COMPANY_NAME "donkirschbaum"
  BUNDLE_ID com.donkirschbaum.stellwerk
  PLUGIN_MANUFACTURER_CODE Dnkb
  PLUGIN_CODE Stlw
  FORMATS ${SW_FORMATS}
  PRODUCT_NAME "STELLWERK"
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE
  COPY_PLUGIN_AFTER_BUILD FALSE
  NEEDS_WEB_BROWSER TRUE
  AU_MAIN_TYPE kAudioUnitType_MusicDevice
  VST3_CATEGORIES Instrument Synth)

juce_add_binary_data(StellwerkWeb SOURCES Web/index.html)
if(NOT MSVC)
  set_source_files_properties(Source/PluginProcessor.cpp PROPERTIES COMPILE_OPTIONS "-O3;-ffast-math;-fno-finite-math-only")
endif()

target_sources(Stellwerk PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_include_directories(Stellwerk PRIVATE Source)
target_compile_definitions(Stellwerk PUBLIC
  JUCE_WEB_BROWSER=1 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Stellwerk
  PRIVATE juce::juce_audio_utils juce::juce_audio_formats juce::juce_gui_extra StellwerkWeb
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

# Optional: Test der Plugin-Hülle (-DSW_TESTS=ON)
if(SW_TESTS)
  juce_add_console_app(StellwerkTest PRODUCT_NAME "StellwerkTest" NEEDS_WEB_BROWSER TRUE)
  target_sources(StellwerkTest PRIVATE Tests/PluginTest.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
  target_include_directories(StellwerkTest PRIVATE Source)
  target_compile_definitions(StellwerkTest PRIVATE JUCE_WEB_BROWSER=1 JUCE_USE_CURL=0 JucePlugin_Name="STELLWERK")
  target_link_libraries(StellwerkTest PRIVATE juce::juce_audio_utils juce::juce_audio_formats juce::juce_gui_extra StellwerkWeb juce::juce_recommended_config_flags)
endif()
