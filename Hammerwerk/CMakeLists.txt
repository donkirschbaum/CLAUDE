cmake_minimum_required(VERSION 3.22)
project(Hammerwerk VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>") # Windows: keine Zusatzinstallation noetig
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

if(NOT DEFINED HW_FORMATS)
  if(APPLE)
    set(HW_FORMATS AU VST3 Standalone)
  else()
    set(HW_FORMATS VST3 Standalone)
  endif()
endif()

juce_add_plugin(Hammerwerk
  COMPANY_NAME "donkirschbaum"
  BUNDLE_ID com.donkirschbaum.hammerwerk
  PLUGIN_MANUFACTURER_CODE Dnkb
  PLUGIN_CODE Hmwk
  FORMATS ${HW_FORMATS}
  PRODUCT_NAME "HAMMERWERK"
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE
  COPY_PLUGIN_AFTER_BUILD FALSE
  NEEDS_WEB_BROWSER TRUE NEEDS_WEBVIEW2 TRUE
  AU_MAIN_TYPE kAudioUnitType_MusicDevice
  VST3_CATEGORIES Instrument Drum)

juce_add_binary_data(HammerwerkWeb SOURCES Web/index.html)
if(NOT MSVC)
  set_source_files_properties(Source/PluginProcessor.cpp PROPERTIES COMPILE_OPTIONS "-O3;-ffast-math;-fno-finite-math-only")
else()
  set_source_files_properties(Source/PluginProcessor.cpp PROPERTIES COMPILE_OPTIONS "/O2;/fp:fast")
endif()

target_sources(Hammerwerk PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_include_directories(Hammerwerk PRIVATE Source)
target_compile_definitions(Hammerwerk PUBLIC
  JUCE_WEB_BROWSER=1 JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Hammerwerk
  PRIVATE juce::juce_audio_utils juce::juce_audio_formats juce::juce_gui_extra HammerwerkWeb
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

# Optional: Test der Plugin-Hülle (-DHW_TESTS=ON)
if(HW_TESTS)
  juce_add_console_app(HammerwerkTest PRODUCT_NAME "HammerwerkTest" NEEDS_WEB_BROWSER TRUE NEEDS_WEBVIEW2 TRUE)
  target_sources(HammerwerkTest PRIVATE Tests/PluginTest.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
  target_include_directories(HammerwerkTest PRIVATE Source)
  target_compile_definitions(HammerwerkTest PRIVATE JUCE_WEB_BROWSER=1 JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1 JUCE_USE_CURL=0 JucePlugin_Name="HAMMERWERK" JUCE_MODAL_LOOPS_PERMITTED=1)
  target_link_libraries(HammerwerkTest PRIVATE juce::juce_audio_utils juce::juce_audio_formats juce::juce_gui_extra HammerwerkWeb juce::juce_recommended_config_flags)
endif()
