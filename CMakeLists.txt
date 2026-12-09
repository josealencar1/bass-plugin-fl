cmake_minimum_required(VERSION 3.22)

project(Subforge VERSION 1.2.0 LANGUAGES C CXX)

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

juce_add_binary_data(SubforgeData SOURCES
    Resources/fonts/Montserrat-Regular.ttf
    Resources/fonts/Montserrat-SemiBold.ttf
    Resources/fonts/Montserrat-ExtraBold.ttf)

juce_add_plugin(Subforge
    COMPANY_NAME                "Hazzard"
    COMPANY_WEBSITE             ""
    BUNDLE_ID                   "com.hazzard.subforge"
    PLUGIN_MANUFACTURER_CODE    Hzrd
    PLUGIN_CODE                 Sbfg
    PRODUCT_NAME                "Subforge"
    DESCRIPTION                 "Bass enhancer, sub generator and saturator - made by Hazzard"
    FORMATS                     VST3
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Distortion EQ)

target_sources(Subforge PRIVATE
    Source/BassEngine.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(Subforge PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(Subforge
    PRIVATE
        SubforgeData
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

if (HAZZARD_BUILD_TESTS)
    enable_testing()
    juce_add_console_app(SubforgeTests PRODUCT_NAME "SubforgeTests")
    target_sources(SubforgeTests PRIVATE
        tests/EngineTests.cpp
        Source/BassEngine.cpp)
    target_include_directories(SubforgeTests PRIVATE Source)
    target_compile_definitions(SubforgeTests PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0)
    target_link_libraries(SubforgeTests
        PRIVATE
            juce::juce_audio_basics
            juce::juce_dsp
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
    add_test(NAME SubforgeTests COMMAND SubforgeTests)
endif()

option(HAZZARD_BUILD_PREVIEW "Build the screenshot / audio preview tool" OFF)

if (HAZZARD_BUILD_PREVIEW)
    juce_add_console_app(SubforgePreview PRODUCT_NAME "SubforgePreview")
    target_sources(SubforgePreview PRIVATE
        tools/Preview.cpp
        Source/BassEngine.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp)
    target_include_directories(SubforgePreview PRIVATE Source)
    target_compile_definitions(SubforgePreview PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JucePlugin_Name="Subforge"
        JucePlugin_VersionString="${PROJECT_VERSION}")
    target_link_libraries(SubforgePreview
        PRIVATE
            SubforgeData
            juce::juce_audio_utils
            juce::juce_dsp
        PUBLIC
            juce::juce_recommended_config_flags)
endif()
