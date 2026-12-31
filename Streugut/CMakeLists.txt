cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
project(Streugut VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>") # Windows: keine Laufzeit nachinstallieren
if(MSVC)
  add_compile_options(/utf-8)
endif()

# Lokale JUCE-Kopie optional mit -DJUCE_DIR=/pfad/zu/JUCE
if(DEFINED JUCE_DIR)
  add_subdirectory(${JUCE_DIR} juce)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.12 GIT_SHALLOW ON)
  FetchContent_MakeAvailable(JUCE)
endif()

set(SG_FORMATS VST3 Standalone)
if(APPLE)
  list(APPEND SG_FORMATS AU)
endif()

juce_add_plugin(Streugut
  COMPANY_NAME "donkirschbaum" BUNDLE_ID com.donkirschbaum.streugut
  PLUGIN_MANUFACTURER_CODE Dnkb PLUGIN_CODE Strg
  FORMATS ${SG_FORMATS} PRODUCT_NAME "STREUGUT"
  IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE COPY_PLUGIN_AFTER_BUILD FALSE NEEDS_WEB_BROWSER TRUE NEEDS_WEBVIEW2 TRUE
  AU_MAIN_TYPE kAudioUnitType_MusicDevice VST3_CATEGORIES Instrument Synth)

juce_add_binary_data(StreugutWeb SOURCES Web/index.html)
if(NOT MSVC)
  set_source_files_properties(Source/PluginProcessor.cpp PROPERTIES COMPILE_OPTIONS "-O3")
endif()
set(SG_SOURCES Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_sources(Streugut PRIVATE ${SG_SOURCES})
target_include_directories(Streugut PRIVATE Source)
target_compile_definitions(Streugut PUBLIC JUCE_WEB_BROWSER=1 JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Streugut PRIVATE juce::juce_audio_utils juce::juce_gui_extra StreugutWeb PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

option(SG_TESTS "Test der Plugin-Huelle bauen" OFF)
if(SG_TESTS)
  add_executable(StreugutEngineTest Tests/EngineTest.cpp)
  juce_add_console_app(StreugutTest PRODUCT_NAME "StreugutTest" NEEDS_WEB_BROWSER TRUE NEEDS_WEBVIEW2 TRUE)
  target_sources(StreugutTest PRIVATE Tests/PluginTest.cpp ${SG_SOURCES})
  target_include_directories(StreugutTest PRIVATE Source)
  target_compile_definitions(StreugutTest PRIVATE JUCE_WEB_BROWSER=1 JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1 JUCE_USE_CURL=0 JucePlugin_Name="STREUGUT")
  target_link_libraries(StreugutTest PRIVATE juce::juce_audio_utils juce::juce_gui_extra StreugutWeb juce::juce_recommended_config_flags)
endif()
