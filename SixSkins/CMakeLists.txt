cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
project(SixSkins VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(JUCE_DIR "" CACHE PATH "Local JUCE checkout (optional)")
if(JUCE_DIR)
  add_subdirectory(${JUCE_DIR} juce)
else()
  include(FetchContent)
  FetchContent_Declare(juce GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.9 GIT_SHALLOW ON)
  FetchContent_MakeAvailable(juce)
endif()

set(FORMATS VST3 Standalone)
set(WEBVIEW "")
if(WIN32)
  set(WEBVIEW NEEDS_WEBVIEW2 TRUE)
endif()
if(APPLE)
  list(APPEND FORMATS AU)
  enable_language(OBJC OBJCXX)
endif()

juce_add_plugin(SixSkins
  PRODUCT_NAME "Six Skins" COMPANY_NAME "donkirschbaum" BUNDLE_ID com.donkirschbaum.sixskins
  PLUGIN_MANUFACTURER_CODE Dnkb PLUGIN_CODE Sxsk FORMATS ${FORMATS}
  IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_WEB_BROWSER TRUE
  VST3_CATEGORIES Instrument Drum AU_MAIN_TYPE kAudioUnitType_MusicDevice ${WEBVIEW})
juce_generate_juce_header(SixSkins)
juce_add_binary_data(SixSkinsUI SOURCES dist/index.html)
target_sources(SixSkins PRIVATE plugin/Plugin.cpp)
target_compile_definitions(SixSkins PUBLIC JUCE_WEB_BROWSER=1 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(SixSkins PRIVATE SixSkinsUI juce::juce_audio_utils juce::juce_gui_extra
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)
if(WIN32)
  target_compile_definitions(SixSkins PUBLIC JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1)
endif()
if(NOT MSVC)
  target_compile_options(SixSkins PRIVATE $<$<CONFIG:Release>:-O3>)
endif()
