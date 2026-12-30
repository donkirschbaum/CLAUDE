cmake_minimum_required(VERSION 3.22)
project(Hundertwerk VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>") # Windows: no extra runtime to install

# Local JUCE copy with -DJUCE_DIR=/path/to/JUCE, otherwise it is fetched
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

juce_add_plugin(Hundertwerk
  COMPANY_NAME "donkirschbaum"
  BUNDLE_ID com.donkirschbaum.hundertwerk
  PLUGIN_MANUFACTURER_CODE Dnkb
  PLUGIN_CODE Hndw
  FORMATS ${HW_FORMATS}
  PRODUCT_NAME "HUNDERTWERK"
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT TRUE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE
  COPY_PLUGIN_AFTER_BUILD FALSE
  NEEDS_WEB_BROWSER TRUE NEEDS_WEBVIEW2 TRUE
  AU_MAIN_TYPE kAudioUnitType_MusicDevice
  VST3_CATEGORIES Instrument Synth)

juce_add_binary_data(HundertwerkWeb SOURCES Web/index.html)
if(NOT MSVC)
  set_source_files_properties(Source/PluginProcessor.cpp PROPERTIES COMPILE_OPTIONS "-O3;-ffast-math;-fno-finite-math-only")
endif()

target_sources(Hundertwerk PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_include_directories(Hundertwerk PRIVATE Source)
target_compile_definitions(Hundertwerk PUBLIC
  JUCE_WEB_BROWSER=1 JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Hundertwerk
  PRIVATE juce::juce_audio_utils juce::juce_audio_formats juce::juce_gui_extra HundertwerkWeb
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

# Optional: test of the plugin shell (-DHW_TESTS=ON)
if(HW_TESTS)
  juce_add_console_app(HundertwerkTest PRODUCT_NAME "HundertwerkTest" NEEDS_WEB_BROWSER TRUE NEEDS_WEBVIEW2 TRUE)
  target_sources(HundertwerkTest PRIVATE Tests/PluginTest.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
  target_include_directories(HundertwerkTest PRIVATE Source)
  target_compile_definitions(HundertwerkTest PRIVATE JUCE_WEB_BROWSER=1 JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1 JUCE_USE_CURL=0 JucePlugin_Name="HUNDERTWERK" JUCE_MODAL_LOOPS_PERMITTED=1)
  target_link_libraries(HundertwerkTest PRIVATE juce::juce_audio_utils juce::juce_audio_formats juce::juce_gui_extra HundertwerkWeb juce::juce_recommended_config_flags)
endif()
