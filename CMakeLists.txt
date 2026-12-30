cmake_minimum_required(VERSION 3.22)
project(AbissalBaixo VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

if(DEFINED JUCE_DIR_LOCAL)
  add_subdirectory(${JUCE_DIR_LOCAL} JUCE)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
                       GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)
endif()

set(FORMATS VST3 Standalone)
if(APPLE)
  list(APPEND FORMATS AU)
endif()

juce_add_plugin(AbissalBaixo
  PRODUCT_NAME "Abissal Baixo"
  COMPANY_NAME "Abissal"
  PLUGIN_MANUFACTURER_CODE Abss
  PLUGIN_CODE Abbx
  FORMATS ${FORMATS}
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT FALSE
  VST3_CATEGORIES Fx Distortion
  COPY_PLUGIN_AFTER_BUILD FALSE)
juce_generate_juce_header(AbissalBaixo)
target_sources(AbissalBaixo PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(AbissalBaixo PUBLIC
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(AbissalBaixo
  PRIVATE juce::juce_audio_utils juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

option(ABISSAL_TESTS "Teste offline" OFF)
if(ABISSAL_TESTS)
  add_executable(AbissalTest Tests/Test.cpp)
  target_link_libraries(AbissalTest PRIVATE AbissalBaixo)
  target_include_directories(AbissalTest PRIVATE Source
    $<TARGET_PROPERTY:AbissalBaixo,INCLUDE_DIRECTORIES>)
  target_compile_definitions(AbissalTest PRIVATE $<TARGET_PROPERTY:AbissalBaixo,COMPILE_DEFINITIONS>)
endif()
