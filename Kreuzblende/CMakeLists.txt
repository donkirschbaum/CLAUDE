cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
project(Kreuzblende VERSION 1.0.0 LANGUAGES C CXX)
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

set(KB_FORMATS VST3 Standalone)
if(APPLE)
  list(APPEND KB_FORMATS AU)
endif()

juce_add_plugin(Kreuzblende
  COMPANY_NAME "donkirschbaum" BUNDLE_ID com.donkirschbaum.kreuzblende
  PLUGIN_MANUFACTURER_CODE Dnkb PLUGIN_CODE Krzb
  FORMATS ${KB_FORMATS} PRODUCT_NAME "KREUZBLENDE"
  IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE COPY_PLUGIN_AFTER_BUILD FALSE NEEDS_WEB_BROWSER TRUE NEEDS_WEBVIEW2 TRUE
  MICROPHONE_PERMISSION_ENABLED TRUE MICROPHONE_PERMISSION_TEXT "KREUZBLENDE nimmt den Eingang in den Live-Puffer auf."
  AU_MAIN_TYPE kAudioUnitType_MusicDevice VST3_CATEGORIES Instrument Sampler)

juce_add_binary_data(KreuzWeb SOURCES Web/index.html)
if(NOT MSVC)
  set_source_files_properties(Source/PluginProcessor.cpp PROPERTIES COMPILE_OPTIONS "-O3")
endif()
set(KB_SOURCES Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_sources(Kreuzblende PRIVATE ${KB_SOURCES})
target_include_directories(Kreuzblende PRIVATE Source)
target_compile_definitions(Kreuzblende PUBLIC JUCE_WEB_BROWSER=1 JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Kreuzblende PRIVATE juce::juce_audio_utils juce::juce_gui_extra KreuzWeb PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

option(KB_TESTS "Test der Plugin-Huelle bauen" OFF)
if(KB_TESTS)
  add_executable(KreuzEngineTest Tests/EngineTest.cpp)
  juce_add_console_app(KreuzTest PRODUCT_NAME "KreuzTest" NEEDS_WEB_BROWSER TRUE NEEDS_WEBVIEW2 TRUE)
  target_sources(KreuzTest PRIVATE Tests/PluginTest.cpp ${KB_SOURCES})
  target_include_directories(KreuzTest PRIVATE Source)
  target_compile_definitions(KreuzTest PRIVATE JUCE_WEB_BROWSER=1 JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1 JUCE_USE_CURL=0 JucePlugin_Name="KREUZBLENDE")
  target_link_libraries(KreuzTest PRIVATE juce::juce_audio_utils juce::juce_gui_extra KreuzWeb juce::juce_recommended_config_flags)
endif()
