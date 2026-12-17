cmake_minimum_required(VERSION 3.22)

set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Universal binary (Apple Silicon + Intel)")

# SKRAZY by Asher Swissa: one-knob pitch + stutter FX with a GRAB button.
project(SKRAZY VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Pass -DFETCHCONTENT_SOURCE_DIR_JUCE=/path/to/JUCE to use a local JUCE checkout
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(JUCE)

set(FORMATS_LIST VST3 Standalone)
if(APPLE)
    list(APPEND FORMATS_LIST AU)
endif()

# The codes are the ones SKRAZY shipped with, so saved projects still load it
juce_add_plugin(Skrazy
    COMPANY_NAME             "SKAZI"
    BUNDLE_ID                com.asherswissa.skrazy
    PLUGIN_MANUFACTURER_CODE Ashs
    PLUGIN_CODE              Skrz
    FORMATS                  ${FORMATS_LIST}
    PRODUCT_NAME             "SKRAZY"
    ICON_BIG             "${CMAKE_CURRENT_SOURCE_DIR}/../Resources/icons/Skrazy.png"
    IS_SYNTH                 FALSE
    NEEDS_MIDI_INPUT         FALSE
    NEEDS_MIDI_OUTPUT        FALSE
    IS_MIDI_EFFECT           FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD  FALSE
    VST3_CATEGORIES          Fx Pitch\ Shift
    AU_MAIN_TYPE             kAudioUnitType_Effect)

target_sources(Skrazy PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

juce_add_binary_data(SkrazyAssets SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/../Resources/skazi_logo.png")

target_compile_definitions(Skrazy PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

option(SKRAZY_TESTS "Build the offline test host" OFF)
if(SKRAZY_TESTS)
    # Loads the built VST3 like a DAW and renders demo WAVs
    juce_add_console_app(SkrazyTest PRODUCT_NAME "SkrazyTest")
    target_sources(SkrazyTest PRIVATE Tests/SkrazyTest.cpp)
    target_compile_definitions(SkrazyTest PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(SkrazyTest PRIVATE juce::juce_audio_processors juce::juce_audio_formats juce::juce_recommended_config_flags)
endif()

target_link_libraries(Skrazy
    PRIVATE
        SkrazyAssets
        juce::juce_audio_utils
            PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
