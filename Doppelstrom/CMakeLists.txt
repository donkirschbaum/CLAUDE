cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "" FORCE)
project(Doppelstrom VERSION 1.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

set(JUCE_PATH "" CACHE PATH "Optional local JUCE checkout")
if(JUCE_PATH)
  add_subdirectory(${JUCE_PATH} JUCE)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.10 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)
endif()

set(FORMATS VST3)
if(APPLE)
  enable_language(OBJCXX)
  list(APPEND FORMATS AU)
endif()

juce_add_plugin(Doppelstrom
  COMPANY_NAME "donkirschbaum"
  BUNDLE_ID "com.donkirschbaum.doppelstrom"
  PLUGIN_MANUFACTURER_CODE Dnkb
  PLUGIN_CODE Dpst
  FORMATS ${FORMATS}
  PRODUCT_NAME "Doppelstrom"
  VST3_CATEGORIES Fx Filter Delay
  AU_MAIN_TYPE kAudioUnitType_Effect
  COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(Doppelstrom PRIVATE Source/Processor.cpp Source/Editor.cpp)
target_compile_definitions(Doppelstrom PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Doppelstrom
  PRIVATE juce::juce_audio_utils juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

enable_testing()
add_executable(EngineTest Tests/EngineTest.cpp)
if(MSVC)
  target_compile_definitions(EngineTest PRIVATE _USE_MATH_DEFINES)
endif()
add_test(NAME engine COMMAND EngineTest)

# Headless check of the plugin shell; optionally renders the editor to a PNG.
juce_add_console_app(PluginTest PRODUCT_NAME "PluginTest")
target_sources(PluginTest PRIVATE Tests/PluginTest.cpp Source/Processor.cpp Source/Editor.cpp)
target_compile_definitions(PluginTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Doppelstrom")
target_link_libraries(PluginTest PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
if(APPLE)   # tests only run on the build machine, one architecture is enough
  set_target_properties(PluginTest EngineTest PROPERTIES OSX_ARCHITECTURES "${CMAKE_HOST_SYSTEM_PROCESSOR}")
endif()
add_test(NAME plugin COMMAND PluginTest)
