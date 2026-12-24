cmake_minimum_required(VERSION 3.22)

# The oldest macOS it runs on: every Apple silicon Mac, and Intel ones back to about 2014. Windows ignores this.
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Oldest macOS supported")

project(FrequencyMaximizer VERSION 0.3.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Static MSVC runtime, so the download needs no VC++ redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# JUCE - local copy, the one next door in MathParameter, or fetch it.
if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    add_subdirectory(JUCE)
elseif (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../MathParameter/JUCE/CMakeLists.txt")
    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../MathParameter/JUCE" JUCE-build)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.14
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

include(brandkit/brandkit.cmake)

# The manufacturer and plugin codes never change: DAWs find the plugin in saved
# projects by them, whatever it is called.
juce_add_plugin(FreqMaximizer
    VERSION                  ${PROJECT_VERSION}
    COMPANY_NAME             "${BRAND}"
    PLUGIN_MANUFACTURER_CODE Labs
    PLUGIN_CODE              FrMx
    FORMATS                  VST3 AU Standalone
    PRODUCT_NAME             "${BRAND} Frequency Maximizer"
    ICON_BIG                 "${CMAKE_CURRENT_SOURCE_DIR}/brandkit/farmer-icon.png"
    BUNDLE_ID                "com.lab.freqmaximizer"
    IS_SYNTH                 FALSE
    NEEDS_MIDI_INPUT         FALSE
    NEEDS_MIDI_OUTPUT        FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD  FALSE)

target_sources(FreqMaximizer PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/BandSplitter.cpp
    Source/PeakLimiter.cpp
    Source/SpectrumAnalyzer.cpp
    Source/SpectrumComponent.cpp)

target_compile_definitions(FreqMaximizer PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

brandkit_add(FreqMaximizer
    PRODUCT "${BRAND} Frequency Maximizer"
    REPO    ${BRAND_SLUG}-Frequency-Maximizer
    KEY     frequency-maximizer-win64)

target_link_libraries(FreqMaximizer PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_gui_extra
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)
