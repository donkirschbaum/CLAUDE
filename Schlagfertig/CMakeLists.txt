cmake_minimum_required(VERSION 3.22)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>") # keine VC-Laufzeit noetig
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
project(Schlagfertig VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Lokale JUCE-Kopie optional mit -DJUCE_DIR=/pfad/zu/JUCE
if(DEFINED JUCE_DIR)
  add_subdirectory(${JUCE_DIR} juce)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.12 GIT_SHALLOW ON)
  FetchContent_MakeAvailable(JUCE)
endif()

set(SF_FORMATS VST3 Standalone)
if(APPLE)
  list(APPEND SF_FORMATS AU)
endif()

juce_add_plugin(Schlagfertig
  COMPANY_NAME "donkirschbaum" BUNDLE_ID com.donkirschbaum.schlagfertig
  PLUGIN_MANUFACTURER_CODE Dnkb PLUGIN_CODE Slgf
  FORMATS ${SF_FORMATS} PRODUCT_NAME "SCHLAGFERTIG"
  IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE COPY_PLUGIN_AFTER_BUILD FALSE NEEDS_WEB_BROWSER TRUE NEEDS_WEBVIEW2 TRUE
  MICROPHONE_PERMISSION_ENABLED TRUE MICROPHONE_PERMISSION_TEXT "SCHLAGFERTIG nimmt Samples ueber den Eingang auf."
  AU_MAIN_TYPE kAudioUnitType_MusicDevice VST3_CATEGORIES Instrument Sampler)

if(MSVC)
  add_compile_options(/utf-8 /bigobj)
  add_compile_definitions(JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1)
endif()
juce_add_binary_data(SchlagWeb SOURCES Web/index.html)
if(NOT MSVC)
  set_source_files_properties(Source/PluginProcessor.cpp PROPERTIES COMPILE_OPTIONS "-O3")
endif()
set(SF_SOURCES Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_sources(Schlagfertig PRIVATE ${SF_SOURCES})
target_include_directories(Schlagfertig PRIVATE Source)
target_compile_definitions(Schlagfertig PUBLIC JUCE_WEB_BROWSER=1 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Schlagfertig PRIVATE juce::juce_audio_utils juce::juce_gui_extra SchlagWeb PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

option(SF_TESTS "Test der Plugin-Huelle bauen" OFF)
if(SF_TESTS)
  juce_add_console_app(SchlagTest PRODUCT_NAME "SchlagTest" NEEDS_WEB_BROWSER TRUE NEEDS_WEBVIEW2 TRUE)
  target_sources(SchlagTest PRIVATE Tests/PluginTest.cpp ${SF_SOURCES})
  target_include_directories(SchlagTest PRIVATE Source)
  target_compile_definitions(SchlagTest PRIVATE JUCE_WEB_BROWSER=1 JUCE_USE_CURL=0 JucePlugin_Name="SCHLAGFERTIG")
  target_link_libraries(SchlagTest PRIVATE juce::juce_audio_utils juce::juce_gui_extra SchlagWeb juce::juce_recommended_config_flags)
endif()
