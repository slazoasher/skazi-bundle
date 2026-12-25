cmake_minimum_required(VERSION 3.22)

set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Universal binary (Apple Silicon + Intel)")

# MEGAPHONE by Asher Swissa: phone, radio and megaphone voices, 10 machines.
project(MEGAPHONE VERSION 1.1.0)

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

# The codes are the ones MEGAPHONE shipped with, so saved projects still load it
juce_add_plugin(Megaphone
    COMPANY_NAME             "SKAZI"
    BUNDLE_ID                com.asherswissa.megaphone
    PLUGIN_MANUFACTURER_CODE Ashs
    PLUGIN_CODE              Mgph
    FORMATS                  ${FORMATS_LIST}
    PRODUCT_NAME             "MEGAPHONE"
    ICON_BIG             "${CMAKE_CURRENT_SOURCE_DIR}/../Resources/icons/Megaphone.png"
    IS_SYNTH                 FALSE
    NEEDS_MIDI_INPUT         FALSE
    NEEDS_MIDI_OUTPUT        FALSE
    IS_MIDI_EFFECT           FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD  FALSE
    VST3_CATEGORIES          Fx
    AU_MAIN_TYPE             kAudioUnitType_Effect)

juce_add_binary_data(MegaphoneAssets SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/../Resources/skazi_logo.png"
    "Resources/skins/skin0_off.jpg"
    "Resources/skins/skin0_on.jpg"
    "Resources/skins/skin1_off.jpg"
    "Resources/skins/skin1_on.jpg"
    "Resources/skins/skin2_off.jpg"
    "Resources/skins/skin2_on.jpg"
    "Resources/skins/skin3_off.jpg"
    "Resources/skins/skin3_on.jpg"
    "Resources/skins/skin4_off.jpg"
    "Resources/skins/skin4_on.jpg"
    "Resources/skins/skin5_off.jpg"
    "Resources/skins/skin5_on.jpg"
    "Resources/skins/skin6_off.jpg"
    "Resources/skins/skin6_on.jpg"
    "Resources/skins/skin7_off.jpg"
    "Resources/skins/skin7_on.jpg"
    "Resources/skins/skin8_off.jpg"
    "Resources/skins/skin8_on.jpg"
    "Resources/skins/skin9_off.jpg"
    "Resources/skins/skin9_on.jpg")

set(MEGAPHONE_SOURCES Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/DeviceArt.cpp)
target_sources(Megaphone PRIVATE ${MEGAPHONE_SOURCES})

target_compile_definitions(Megaphone PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(Megaphone
    PRIVATE
        MegaphoneAssets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

option(MEGAPHONE_TESTS "Build the offline test tool" OFF)
if(MEGAPHONE_TESTS)
    # Runs every preset on a voice WAV, checks the output, writes WAVs and editor screenshots
    juce_add_console_app(MegaphoneTest PRODUCT_NAME "MegaphoneTest")
    target_sources(MegaphoneTest PRIVATE Tests/MegaphoneTest.cpp ${MEGAPHONE_SOURCES})
    target_compile_definitions(MegaphoneTest PRIVATE JucePlugin_Name="MEGAPHONE" JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(MegaphoneTest PRIVATE MegaphoneAssets juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
endif()
