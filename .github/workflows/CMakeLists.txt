cmake_minimum_required(VERSION 3.22)
project(HexMelody VERSION 0.1.0)
set(CMAKE_CXX_STANDARD 17)
include(FetchContent)
FetchContent_Declare(juce GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4)
FetchContent_MakeAvailable(juce)
juce_add_plugin(HexMelody
    PRODUCT_NAME "Ghost Melodys" PLUGIN_NAME "Ghost Melody's" COMPANY_NAME "DJAMP"
    PLUGIN_MANUFACTURER_CODE Hhmu PLUGIN_CODE Hxml FORMATS VST3 Standalone
    IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT TRUE)
target_sources(HexMelody PRIVATE Source/Plugin.cpp)
target_compile_definitions(HexMelody PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
if(MSVC)
  target_compile_options(HexMelody PRIVATE /utf-8)
endif()
target_link_libraries(HexMelody PRIVATE juce::juce_audio_utils juce::juce_recommended_config_flags)
