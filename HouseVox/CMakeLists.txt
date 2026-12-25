cmake_minimum_required(VERSION 3.22)
project(HouseVox VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Lokale JUCE-Kopie optional ueber -DJUCE_DIR=/pfad/zu/JUCE, sonst automatisch laden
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

if(NOT DEFINED HV_FORMATS)
  set(HV_FORMATS AU VST3 Standalone)
endif()

juce_add_plugin(HouseVox
  COMPANY_NAME "donkirschbaum"
  BUNDLE_ID com.donkirschbaum.housevox
  PLUGIN_MANUFACTURER_CODE Dnkb
  PLUGIN_CODE Hvox
  FORMATS ${HV_FORMATS}
  PRODUCT_NAME "HOUSE VOX"
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE
  COPY_PLUGIN_AFTER_BUILD FALSE
  NEEDS_WEB_BROWSER TRUE
  AU_MAIN_TYPE kAudioUnitType_MusicDevice
  VST3_CATEGORIES Instrument Sampler)

juce_add_binary_data(HouseVoxWeb SOURCES Web/index.html)

target_sources(HouseVox PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_include_directories(HouseVox PRIVATE Source)
target_compile_definitions(HouseVox PUBLIC
  JUCE_WEB_BROWSER=1 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(HouseVox
  PRIVATE juce::juce_audio_utils juce::juce_gui_extra HouseVoxWeb
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

if(HV_TESTS)
  juce_add_console_app(HouseVoxTest PRODUCT_NAME "HouseVoxTest" NEEDS_WEB_BROWSER TRUE)
  target_sources(HouseVoxTest PRIVATE Tests/PluginTest.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
  target_include_directories(HouseVoxTest PRIVATE Source)
  target_compile_definitions(HouseVoxTest PRIVATE JUCE_WEB_BROWSER=1 JUCE_USE_CURL=0 JucePlugin_Name="HOUSE VOX")
  target_link_libraries(HouseVoxTest PRIVATE juce::juce_audio_utils juce::juce_gui_extra HouseVoxWeb juce::juce_recommended_config_flags)
endif()
