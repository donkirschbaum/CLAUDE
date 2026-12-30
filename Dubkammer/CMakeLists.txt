cmake_minimum_required(VERSION 3.22)
project(Dubkammer VERSION 1.5.1 LANGUAGES C CXX)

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

if(NOT DEFINED DK_FORMATS)
  set(DK_FORMATS AU VST3 Standalone)
endif()

juce_add_plugin(Dubkammer
  COMPANY_NAME "donkirschbaum"
  BUNDLE_ID com.donkirschbaum.dubkammer
  PLUGIN_MANUFACTURER_CODE Dnkb
  PLUGIN_CODE Dbkm
  FORMATS ${DK_FORMATS}
  PRODUCT_NAME "DUBKAMMER"
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE
  COPY_PLUGIN_AFTER_BUILD FALSE
  NEEDS_WEB_BROWSER TRUE
  NEEDS_WEBVIEW2 TRUE
  AU_MAIN_TYPE kAudioUnitType_MusicDevice
  VST3_CATEGORIES Instrument Synth)

juce_add_binary_data(DubkammerWeb SOURCES Web/index.html)
if(NOT MSVC)
  set_source_files_properties(Source/PluginProcessor.cpp PROPERTIES COMPILE_OPTIONS "-O3;-ffast-math;-fno-finite-math-only")
endif()

target_sources(Dubkammer PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_include_directories(Dubkammer PRIVATE Source)
target_compile_definitions(Dubkammer PUBLIC
  JUCE_WEB_BROWSER=1 JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Dubkammer
  PRIVATE juce::juce_audio_utils juce::juce_gui_extra DubkammerWeb
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

# Optional: Test der Plugin-Hülle (-DDK_TESTS=ON)
if(DK_TESTS)
  juce_add_console_app(DubkammerTest PRODUCT_NAME "DubkammerTest" NEEDS_WEB_BROWSER TRUE NEEDS_WEBVIEW2 TRUE)
  target_sources(DubkammerTest PRIVATE Tests/PluginTest.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
  target_include_directories(DubkammerTest PRIVATE Source)
  target_compile_definitions(DubkammerTest PRIVATE JUCE_WEB_BROWSER=1 JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1 JUCE_USE_CURL=0 JucePlugin_Name="DUBKAMMER")
  target_link_libraries(DubkammerTest PRIVATE juce::juce_audio_utils juce::juce_gui_extra DubkammerWeb juce::juce_recommended_config_flags)
endif()
