cmake_minimum_required(VERSION 3.22)

# Minimum macOS version: 10.13 (High Sierra) on Intel.
# The arm64 (Apple Silicon) slice automatically gets 11.0 as its minimum.
# This must be set before project().
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")

project(RetroVerbRM VERSION 1.2.1)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.10
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(RetroVerbRM
    COMPANY_NAME            "keiso"
    COMPANY_COPYRIGHT       "Copyright (c) 2026 keiso"
    BUNDLE_ID               "com.keiso.retroverbrm"
    PLUGIN_MANUFACTURER_CODE Keis
    PLUGIN_CODE             RVRM
    FORMATS                 VST3 AU Standalone
    PRODUCT_NAME            "ReviVerb RM"
    DESCRIPTION             "Digital reverb in the style of a classic early-1980s hardware reverb (NonLin / Reverse / Ambience programs)"
    IS_SYNTH                FALSE
    NEEDS_MIDI_INPUT        FALSE
    NEEDS_MIDI_OUTPUT       FALSE
    IS_MIDI_EFFECT          FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES         Fx Reverb
    AU_MAIN_TYPE            kAudioUnitType_Effect
)

juce_generate_juce_header(RetroVerbRM)

target_sources(RetroVerbRM PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)

target_compile_definitions(RetroVerbRM PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(RetroVerbRM
    PRIVATE juce::juce_audio_utils juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# Optional headless DSP test harness (not part of the shipped plugin build;
# the GitHub workflow does not enable it).
option(RETRO_VERB_RM_BUILD_TESTS "Build the ReviVerb RM DSP test harness" OFF)
if(RETRO_VERB_RM_BUILD_TESTS)
    juce_add_console_app(RetroVerbRMTest PRODUCT_NAME "RetroVerbRMTest" VERSION 1.2.1)
    juce_generate_juce_header(RetroVerbRMTest)
    target_sources(RetroVerbRMTest PRIVATE
        Test/TestMain.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_compile_definitions(RetroVerbRMTest PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JucePlugin_Name="ReviVerb RM"
        JucePlugin_Desc="Digital reverb"
        JucePlugin_Manufacturer="keiso"
        JucePlugin_ManufacturerCode=0x4b656973
        JucePlugin_PluginCode=0x5256524d
        JucePlugin_VersionString="1.2.1")
    target_link_libraries(RetroVerbRMTest
        PRIVATE juce::juce_audio_utils juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics
        PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endif()

# UI capture tool (Linux local check): renders the editor without a
# window frame to ui-capture.png in the project folder. Build with
# -DRETRO_VERB_RM_BUILD_CAPTURE=ON, run the console app from the project
# folder, then LOOK at the PNG for overflow / overlap / clipped
# labels (standing rule, 2026-12-07).
option(RETRO_VERB_RM_BUILD_CAPTURE "Build the UI capture tool" OFF)
if(RETRO_VERB_RM_BUILD_CAPTURE)
    juce_add_console_app(RetroVerbRMCapture PRODUCT_NAME "RetroVerbRMCapture" VERSION 1.2.1)
    juce_generate_juce_header(RetroVerbRMCapture)
    target_sources(RetroVerbRMCapture PRIVATE Tools/CaptureMain.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_compile_definitions(RetroVerbRMCapture PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="ReviVerb RM" JucePlugin_Desc="Digital reverb" JucePlugin_Manufacturer="keiso" JucePlugin_ManufacturerCode=0x4b656973 JucePlugin_PluginCode=0x5256524d JucePlugin_VersionString="1.2.1")
    target_link_libraries(RetroVerbRMCapture PRIVATE juce::juce_audio_utils juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endif()
