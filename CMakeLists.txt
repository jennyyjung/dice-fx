cmake_minimum_required(VERSION 3.22)

set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS architectures")
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project(DiceFX VERSION 0.4.0 LANGUAGES C CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(DICEFX_BUILD_TESTS "Build the test suite" ON)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 9.0.7
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

set(DICEFX_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND DICEFX_FORMATS AU)
endif()

# The two four-character codes identify the plugin inside saved Live sets. Never change them.
juce_add_plugin(DiceFX
    PRODUCT_NAME "Dice FX"
    COMPANY_NAME "bisu"
    BUNDLE_ID com.bisu.dicefx
    PLUGIN_MANUFACTURER_CODE Bisu
    PLUGIN_CODE DcFx
    FORMATS ${DICEFX_FORMATS}
    VST3_CATEGORIES Fx Delay
    AU_MAIN_TYPE kAudioUnitType_Effect
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE)

juce_add_binary_data(DiceFXAssets SOURCES
    assets/fonts/AlfaSlabOne-Regular.ttf
    assets/fonts/BarlowCondensed-SemiBold.ttf)
set_target_properties(DiceFXAssets PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_sources(DiceFX PRIVATE
    src/Parameters.cpp
    src/PluginProcessor.cpp
    src/dsp/Drive.cpp
    src/dsp/Patterns.cpp
    src/dsp/Repeats.cpp
    src/dsp/ReverseDelay.cpp
    src/dsp/Reverser.cpp
    src/dsp/SafetyStage.cpp
    src/presets/Presets.cpp
    src/ui/FeedbackLever.cpp
    src/ui/Knob.cpp
    src/ui/MixDie.cpp
    src/ui/PatternMenu.cpp
    src/ui/PluginEditor.cpp
    src/ui/PowerButton.cpp
    src/ui/StepBox.cpp
    src/ui/Theme.cpp)

target_sources(DiceFX_Standalone PRIVATE
    src/standalone/LoopPlayer.cpp
    src/standalone/StandaloneApp.cpp)

target_include_directories(DiceFX PUBLIC src)

target_compile_definitions(DiceFX PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP=1)

target_link_libraries(DiceFX
    PRIVATE
        DiceFXAssets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

if(DICEFX_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
