cmake_minimum_required(VERSION 3.22)
project(DeFara VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "" FORCE)
endif()

# JUCE: CI clones it into ./JUCE, or pass -DJUCE_DIR=...
if(DEFINED JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    add_subdirectory(JUCE)
endif()

set(DEFARA_FORMATS VST3)
if(APPLE)
    list(APPEND DEFARA_FORMATS AU)
endif()

juce_add_plugin(DeFara
    COMPANY_NAME "Moon Music Label"
    COMPANY_WEBSITE "https://www.moonmusiclabel.com/"
    BUNDLE_ID com.moonmusiclabel.defara
    PLUGIN_MANUFACTURER_CODE Moon
    PLUGIN_CODE Dfr1
    PRODUCT_NAME "DeFara"
    DESCRIPTION "Transparent volume fader for automation"
    FORMATS ${DEFARA_FORMATS}
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx Tools
    AU_MAIN_TYPE kAudioUnitType_Effect)

set(DEFARA_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_sources(DeFara PRIVATE ${DEFARA_SOURCES})
target_include_directories(DeFara PRIVATE Source)
target_compile_definitions(DeFara PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(DeFara
    PRIVATE juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---- Tests: transparency and fader-law checks ------------------------------
juce_add_console_app(DeFaraTests PRODUCT_NAME "DeFaraTests")
target_sources(DeFaraTests PRIVATE Tests/TestMain.cpp ${DEFARA_SOURCES})
target_include_directories(DeFaraTests PRIVATE Source)
target_compile_definitions(DeFaraTests PRIVATE
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1
    DEFARA_TEST_BUILD=1 JucePlugin_Name="DeFara" JUCE_MODAL_LOOPS_PERMITTED=1)
target_link_libraries(DeFaraTests
    PRIVATE juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
