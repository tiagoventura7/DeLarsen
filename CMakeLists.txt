cmake_minimum_required(VERSION 3.22)

project(DeLarsen VERSION 0.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(APPLE AND NOT CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version" FORCE)
endif()

option(DELARSEN_BUILD_TESTS "Build the offline feedback-loop test" ON)

# ---------------------------------------------------------------- JUCE
# Use a local JUCE checkout with -DJUCE_PATH=/path/to/JUCE, otherwise download it.
if(JUCE_PATH)
    add_subdirectory(${JUCE_PATH} JUCE EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.9
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

# ---------------------------------------------------------------- Plugin formats
set(DELARSEN_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND DELARSEN_FORMATS AU)
elseif(UNIX)
    list(APPEND DELARSEN_FORMATS LV2)
endif()

juce_add_plugin(DeLarsen
    PRODUCT_NAME              "DeLarsen"
    COMPANY_NAME              "Tiago Ventura"
    BUNDLE_ID                 "pt.tiagoventura.delarsen"
    PLUGIN_MANUFACTURER_CODE  Tvnt
    PLUGIN_CODE               Dlrs
    FORMATS                   ${DELARSEN_FORMATS}
    IS_SYNTH                  FALSE
    NEEDS_MIDI_INPUT          FALSE
    NEEDS_MIDI_OUTPUT         FALSE
    IS_MIDI_EFFECT            FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD   FALSE
    VST3_CATEGORIES           Fx Restoration
    AU_MAIN_TYPE              kAudioUnitType_Effect
    LV2URI                    "https://github.com/tiagoventura7/DeLarsen"
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "O DeLarsen precisa do microfone para processar o som ao vivo. / DeLarsen needs the microphone to process live audio.")

target_sources(DeLarsen PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_include_directories(DeLarsen PRIVATE Source)

target_compile_definitions(DeLarsen PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

if(UNIX AND NOT APPLE)
    target_compile_definitions(DeLarsen PUBLIC JUCE_JACK=1 JUCE_ALSA=1)
endif()

target_link_libraries(DeLarsen
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

if(MSVC)
    target_compile_options(DeLarsen PRIVATE /utf-8)
endif()

# ---------------------------------------------------------------- Offline test
if(DELARSEN_BUILD_TESTS)
    juce_add_console_app(DeLarsenTest PRODUCT_NAME "DeLarsenTest")
    target_sources(DeLarsenTest PRIVATE Tests/FeedbackSim.cpp)
    target_include_directories(DeLarsenTest PRIVATE Source)
    target_compile_definitions(DeLarsenTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(DeLarsenTest PRIVATE juce::juce_dsp juce::juce_audio_basics
                          PUBLIC juce::juce_recommended_config_flags)
    if(MSVC)
        target_compile_options(DeLarsenTest PRIVATE /utf-8)
    endif()
endif()

# ---------------------------------------------------------------- Screenshot tool (dev only)
option(DELARSEN_BUILD_SNAPSHOT "Build the screenshot tool (needs a display)" OFF)
if(DELARSEN_BUILD_SNAPSHOT)
    juce_add_console_app(DeLarsenSnapshot PRODUCT_NAME "DeLarsenSnapshot")
    target_sources(DeLarsenSnapshot PRIVATE Tests/Snapshot.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_include_directories(DeLarsenSnapshot PRIVATE Source)
    target_compile_definitions(DeLarsenSnapshot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="DeLarsen" JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(DeLarsenSnapshot PRIVATE juce::juce_audio_utils juce::juce_dsp
                          PUBLIC juce::juce_recommended_config_flags)
endif()
