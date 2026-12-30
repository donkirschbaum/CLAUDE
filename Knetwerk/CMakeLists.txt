cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
project(Knetwerk VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>") # Windows: no runtime to install
if(MSVC)
  add_compile_options(/utf-8)
endif()

# optional local JUCE copy: -DJUCE_DIR=/pfad/zu/JUCE
if(DEFINED JUCE_DIR)
  add_subdirectory(${JUCE_DIR} juce)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.12 GIT_SHALLOW ON)
  FetchContent_MakeAvailable(JUCE)
endif()

set(KW_FORMATS VST3 Standalone)
if(APPLE)
  list(APPEND KW_FORMATS AU)
endif()

juce_add_plugin(Knetwerk
  COMPANY_NAME "donkirschbaum" BUNDLE_ID com.donkirschbaum.knetwerk
  PLUGIN_MANUFACTURER_CODE Dnkb PLUGIN_CODE Knwk
  FORMATS ${KW_FORMATS} PRODUCT_NAME "KNETWERK"
  IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE COPY_PLUGIN_AFTER_BUILD FALSE NEEDS_WEB_BROWSER TRUE NEEDS_WEBVIEW2 TRUE
  MICROPHONE_PERMISSION_ENABLED TRUE MICROPHONE_PERMISSION_TEXT "KNETWERK records and processes your input."
  AU_MAIN_TYPE kAudioUnitType_MusicDevice VST3_CATEGORIES Instrument Sampler)

juce_add_binary_data(KnetWeb SOURCES Web/index.html)
if(NOT MSVC)
  set_source_files_properties(Source/PluginProcessor.cpp PROPERTIES COMPILE_OPTIONS "-O3")
endif()
set(KW_SOURCES Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_sources(Knetwerk PRIVATE ${KW_SOURCES})
target_include_directories(Knetwerk PRIVATE Source)
target_compile_definitions(Knetwerk PUBLIC JUCE_WEB_BROWSER=1 KW_HEIGHT=985 JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Knetwerk PRIVATE juce::juce_audio_utils juce::juce_gui_extra KnetWeb PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

option(KW_TESTS "build the tests" OFF)
if(KW_TESTS)
  add_executable(KnetEngineTest Tests/EngineTest.cpp)
  juce_add_console_app(KnetTest PRODUCT_NAME "KnetTest" NEEDS_WEB_BROWSER TRUE NEEDS_WEBVIEW2 TRUE)
  target_sources(KnetTest PRIVATE Tests/PluginTest.cpp ${KW_SOURCES})
  target_include_directories(KnetTest PRIVATE Source)
  target_compile_definitions(KnetTest PRIVATE JUCE_WEB_BROWSER=1 KW_HEIGHT=985 JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1 JUCE_USE_CURL=0 JucePlugin_Name="KNETWERK")
  target_link_libraries(KnetTest PRIVATE juce::juce_audio_utils juce::juce_gui_extra KnetWeb juce::juce_recommended_config_flags)
endif()
