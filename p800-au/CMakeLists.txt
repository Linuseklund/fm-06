cmake_minimum_required(VERSION 3.22)
project(P800 VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
if(APPLE)
  set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
  set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
endif()

include(FetchContent)
FetchContent_Declare(JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 8.0.15
  GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

set(P800_FORMATS VST3 Standalone)
if(APPLE)
  list(APPEND P800_FORMATS AU)
endif()

juce_add_plugin(P800
  COMPANY_NAME "Linus Eklund"
  BUNDLE_ID com.linuseklund.p800
  PLUGIN_MANUFACTURER_CODE Lnse
  PLUGIN_CODE P8hn
  FORMATS ${P800_FORMATS}
  PRODUCT_NAME "P-800"
  DESCRIPTION "8-voice polyphonic synth inspired by the Korg Poly-800"
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  COPY_PLUGIN_AFTER_BUILD TRUE
  AU_MAIN_TYPE kAudioUnitType_MusicDevice
  VST3_CATEGORIES Instrument Synth)

target_sources(P800 PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(P800 PUBLIC
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(P800
  PRIVATE juce::juce_audio_utils
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
