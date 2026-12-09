cmake_minimum_required(VERSION 3.22)

project(HazzardBass VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Windows: link the C++ runtime statically so the plugin works on any PC
# without having to install the Visual C++ Redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

option(HAZZARD_BUILD_TESTS "Build the DSP test program" ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(HazzardBass
    COMPANY_NAME                "Hazzard"
    COMPANY_WEBSITE             ""
    BUNDLE_ID                   "com.hazzard.hazzardbass"
    PLUGIN_MANUFACTURER_CODE    Hzrd
    PLUGIN_CODE                 HzBs
    PRODUCT_NAME                "Hazzard Bass"
    DESCRIPTION                 "Bass enhancer and saturator - made by Hazzard"
    FORMATS                     VST3
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Distortion EQ)

target_sources(HazzardBass PRIVATE
    Source/BassEngine.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(HazzardBass PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(HazzardBass
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

if (HAZZARD_BUILD_TESTS)
    enable_testing()
    juce_add_console_app(HazzardBassTests PRODUCT_NAME "HazzardBassTests")
    target_sources(HazzardBassTests PRIVATE
        tests/EngineTests.cpp
        Source/BassEngine.cpp)
    target_include_directories(HazzardBassTests PRIVATE Source)
    target_compile_definitions(HazzardBassTests PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0)
    target_link_libraries(HazzardBassTests
        PRIVATE
            juce::juce_audio_basics
            juce::juce_dsp
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
    add_test(NAME HazzardBassTests COMMAND HazzardBassTests)
endif()

option(HAZZARD_BUILD_PREVIEW "Build the screenshot / audio preview tool" OFF)

if (HAZZARD_BUILD_PREVIEW)
    juce_add_console_app(HazzardBassPreview PRODUCT_NAME "HazzardBassPreview")
    target_sources(HazzardBassPreview PRIVATE
        tools/Preview.cpp
        Source/BassEngine.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp)
    target_include_directories(HazzardBassPreview PRIVATE Source)
    target_compile_definitions(HazzardBassPreview PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JucePlugin_Name="Hazzard Bass"
        JucePlugin_VersionString="${PROJECT_VERSION}")
    target_link_libraries(HazzardBassPreview
        PRIVATE
            juce::juce_audio_utils
            juce::juce_dsp
        PUBLIC
            juce::juce_recommended_config_flags)
endif()
