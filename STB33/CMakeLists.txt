cmake_minimum_required(VERSION 3.22)

set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Universal binary (Apple Silicon + Intel)")

# STB33 by Asher Swissa: acid bass line synth with a 64-step accent/slide/note/octave grid sequencer.
# The voice and FX DSP are shared with TBON 303 (../TBON303/Source/dsp). The UI is web/index.html in a
# JUCE web view (WebView2 on Windows: build_bundle.ps1 installs the NuGet package when it is missing).
project(STB33 VERSION 2.0.0)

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

juce_add_plugin(Stb33
    COMPANY_NAME             "SKAZI"
    BUNDLE_ID                com.asherswissa.stb33
    PLUGIN_MANUFACTURER_CODE Ashs
    PLUGIN_CODE              Sb33
    FORMATS                  ${FORMATS_LIST}
    PRODUCT_NAME             "STB33"
    ICON_BIG                 "${CMAKE_CURRENT_SOURCE_DIR}/../Resources/icons/STB33.png"
    IS_SYNTH                 TRUE
    NEEDS_MIDI_INPUT         TRUE
    NEEDS_MIDI_OUTPUT        FALSE
    IS_MIDI_EFFECT           FALSE
    NEEDS_WEBVIEW2           TRUE
    COPY_PLUGIN_AFTER_BUILD  FALSE
    VST3_CATEGORIES          Instrument Synth
    AU_MAIN_TYPE             kAudioUnitType_MusicDevice)

juce_add_binary_data(Stb33Web SOURCES web/index.html web/skazi_logo.png)

target_sources(Stb33 PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(Stb33 PUBLIC
    JUCE_WEB_BROWSER=1
    JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
    JUCE_USE_CURL=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Stb33
    PRIVATE
        Stb33Web
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

option(STB33_TESTS "Build the offline test app" OFF)
if(STB33_TESTS)
    juce_add_console_app(Stb33Test PRODUCT_NAME "Stb33Test")
    target_sources(Stb33Test PRIVATE tests/Stb33Test.cpp Source/PluginProcessor.cpp)
    target_compile_definitions(Stb33Test PRIVATE STB33_NO_EDITOR=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="STB33" JucePlugin_IsSynth=1)
    target_link_libraries(Stb33Test PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
endif()
