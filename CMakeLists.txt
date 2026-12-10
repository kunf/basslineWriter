cmake_minimum_required(VERSION 3.22)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")
endif()

project(BasslineWriter VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(BW_BUILD_PLUGIN "Build the JUCE plugin (VST3/AU/Standalone)" ON)
option(BW_BUILD_TESTS "Build the core unit tests and CLI" ON)

# ---------------------------------------------------------------- core (no JUCE)
add_library(bassline_core STATIC
    Source/core/Theory.cpp
    Source/core/Styles.cpp
    Source/core/Generator.cpp
    Source/core/MidiWriter.cpp)
target_include_directories(bassline_core PUBLIC Source/core)
set_target_properties(bassline_core PROPERTIES POSITION_INDEPENDENT_CODE ON)

if(BW_BUILD_TESTS)
    enable_testing()
    add_executable(bw_tests Tests/GeneratorTests.cpp)
    target_link_libraries(bw_tests PRIVATE bassline_core)
    add_test(NAME core COMMAND bw_tests)

    add_executable(bassgen Tests/bassgen_cli.cpp)
    target_link_libraries(bassgen PRIVATE bassline_core)
endif()

# ---------------------------------------------------------------- plugin
if(BW_BUILD_PLUGIN)
    # Use a local JUCE checkout with -DJUCE_DIR=/path/to/JUCE, otherwise download it.
    if(DEFINED JUCE_DIR)
        add_subdirectory(${JUCE_DIR} ${CMAKE_BINARY_DIR}/JUCE)
    else()
        include(FetchContent)
        FetchContent_Declare(JUCE
            GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
            GIT_TAG 8.0.4
            GIT_SHALLOW ON)
        FetchContent_MakeAvailable(JUCE)
    endif()

    set(BW_FORMATS VST3 Standalone)
    if(APPLE)
        list(APPEND BW_FORMATS AU)
    endif()

    juce_add_plugin(BasslineWriter
        COMPANY_NAME "BasslineWriter"
        BUNDLE_ID "com.basslinewriter.plugin"
        PLUGIN_MANUFACTURER_CODE Bswr
        PLUGIN_CODE Bslw
        FORMATS ${BW_FORMATS}
        PRODUCT_NAME "Bassline Writer"
        IS_SYNTH TRUE
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT TRUE
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        VST3_CATEGORIES Instrument Synth Generator
        AU_MAIN_TYPE kAudioUnitType_MusicDevice
        COPY_PLUGIN_AFTER_BUILD FALSE)

    juce_add_binary_data(BasslineWriterData SOURCES
        Resources/fonts/Inter-Regular.otf
        Resources/fonts/Inter-Medium.otf
        Resources/fonts/Inter-SemiBold.otf
        Resources/fonts/Inter-Bold.otf)
    set_target_properties(BasslineWriterData PROPERTIES POSITION_INDEPENDENT_CODE ON)

    target_sources(BasslineWriter PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/BassSynth.cpp
        Source/ui/PianoRoll.cpp
        Source/ui/Theme.cpp)

    target_compile_definitions(BasslineWriter PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0)

    target_link_libraries(BasslineWriter
        PRIVATE
            bassline_core
            BasslineWriterData
            juce::juce_audio_utils
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)
endif()

# ---------------------------------------------------------------- headless plugin harness
if(BW_BUILD_PLUGIN AND BW_BUILD_TESTS AND NOT APPLE AND NOT WIN32)
    add_executable(bw_plugin_harness Tests/PluginHarness.cpp)
    target_link_libraries(bw_plugin_harness PRIVATE BasslineWriter juce::juce_audio_formats)
endif()
