cmake_minimum_required(VERSION 3.22)
project(Oberton VERSION 1.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>") # Windows: keine Laufzeit nachinstallieren
if(MSVC)
  add_compile_options(/utf-8)
endif()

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

if(NOT DEFINED OB_FORMATS)
  set(OB_FORMATS AU VST3 Standalone)
endif()

juce_add_plugin(Oberton
  COMPANY_NAME "donkirschbaum"
  BUNDLE_ID com.donkirschbaum.oberton
  PLUGIN_MANUFACTURER_CODE Dnkb
  PLUGIN_CODE Obtn
  FORMATS ${OB_FORMATS}
  PRODUCT_NAME "OBERTON"
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE
  COPY_PLUGIN_AFTER_BUILD FALSE
  NEEDS_WEB_BROWSER TRUE NEEDS_WEBVIEW2 TRUE
  AU_MAIN_TYPE kAudioUnitType_MusicDevice
  VST3_CATEGORIES Instrument Synth)

juce_add_binary_data(ObertonWeb SOURCES Web/index.html)
if(NOT MSVC)
  set_source_files_properties(Source/PluginProcessor.cpp PROPERTIES COMPILE_OPTIONS "-O3;-ffast-math;-fno-finite-math-only")
endif()

target_sources(Oberton PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_include_directories(Oberton PRIVATE Source)
target_compile_definitions(Oberton PUBLIC
  JUCE_WEB_BROWSER=1 JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Oberton
  PRIVATE juce::juce_audio_utils juce::juce_gui_extra ObertonWeb
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

# Optional: Test der Plugin-Hülle (-DOB_TESTS=ON)
if(OB_TESTS)
  juce_add_console_app(ObertonTest PRODUCT_NAME "ObertonTest" NEEDS_WEB_BROWSER TRUE NEEDS_WEBVIEW2 TRUE)
  target_sources(ObertonTest PRIVATE Tests/PluginTest.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
  target_include_directories(ObertonTest PRIVATE Source)
  target_compile_definitions(ObertonTest PRIVATE JUCE_WEB_BROWSER=1 JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1 JUCE_USE_CURL=0 JucePlugin_Name="OBERTON")
  target_link_libraries(ObertonTest PRIVATE juce::juce_audio_utils juce::juce_gui_extra ObertonWeb juce::juce_recommended_config_flags)
endif()
