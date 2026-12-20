cmake_minimum_required(VERSION 3.25)

project(Yamabiko VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
endif()

option(YAMABIKO_BUILD_TESTS "Build the DSP test, the renderer and the UI snapshot tool" ON)

# The sources hold UTF-8 text (山彦); MSVC assumes the system code page otherwise.
if(MSVC)
    add_compile_options(/utf-8)
endif()

include(cmake/Dependencies.cmake)

juce_add_binary_data(YamabikoResources
    NAMESPACE YamabikoData
    HEADER_NAME YamabikoData.h
    SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/resources/kotoba-kanji.png)
set_target_properties(YamabikoResources PROPERTIES POSITION_INDEPENDENT_CODE ON)

# YamabikoCore: every plugin / UI source, compiled into each consumer (plugin, tools)
# so each binary gets exactly one copy of the JUCE modules.
add_library(YamabikoCore INTERFACE)
file(GLOB_RECURSE YAMABIKO_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/plugin/*.cpp)
target_sources(YamabikoCore INTERFACE ${YAMABIKO_SOURCES})
target_include_directories(YamabikoCore INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_definitions(YamabikoCore INTERFACE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    JUCE_SILENCE_XCODE_15_LINKER_WARNING=1)
target_link_libraries(YamabikoCore INTERFACE
    YamabikoResources
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_recommended_config_flags)

set(YAMABIKO_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND YAMABIKO_FORMATS AU)
endif()

juce_add_plugin(Yamabiko
    PRODUCT_NAME "Yamabiko"
    COMPANY_NAME "Kotoba Audio"
    BUNDLE_ID "com.kotobaaudio.yamabiko"
    PLUGIN_MANUFACTURER_CODE Ktba
    PLUGIN_CODE Ymbk
    FORMATS ${YAMABIKO_FORMATS}
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx Reverb
    AU_MAIN_TYPE kAudioUnitType_Effect
    MICROPHONE_PERMISSION_ENABLED TRUE)

target_link_libraries(Yamabiko PRIVATE
    YamabikoCore
    juce::juce_recommended_warning_flags
    juce::juce_recommended_lto_flags)

if(YAMABIKO_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
