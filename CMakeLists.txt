cmake_minimum_required(VERSION 3.22)

project(LeDelai
    VERSION 1.0.0
    DESCRIPTION "Vintage analog-style delay with chorus and vibrato, inspired by a famous 70s analog delay pedal"
    LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if (APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS architectures")
endif()

#===============================================================================
# Options
#===============================================================================
option(LEDELAI_BUILD_TOOLS "Build the off-screen GUI preview tool" OFF)
option(LEDELAI_BUILD_TESTS "Build the DSP and processor smoke tests" OFF)
option(LEDELAI_ENABLE_LV2 "Also build an LV2 plug-in on Linux" OFF)

#===============================================================================
# JUCE (local checkout if available, otherwise fetched from GitHub)
#===============================================================================
set(JUCE_DIR "$ENV{JUCE_DIR}" CACHE PATH
    "Path to a JUCE source tree. If empty, local ~/JUCE or FetchContent is used.")

if (NOT JUCE_DIR)
    if (EXISTS "$ENV{HOME}/JUCE/CMakeLists.txt")
        set(JUCE_DIR "$ENV{HOME}/JUCE" CACHE PATH
            "Path to a JUCE source tree. If empty, local ~/JUCE or FetchContent is used." FORCE)
    elseif (EXISTS "$ENV{USERPROFILE}/JUCE/CMakeLists.txt")
        set(JUCE_DIR "$ENV{USERPROFILE}/JUCE" CACHE PATH
            "Path to a JUCE source tree. If empty, local ~/JUCE or FetchContent is used." FORCE)
    endif()
endif()

if (JUCE_DIR)
    message(STATUS "LeDelai: using local JUCE from ${JUCE_DIR}")
    add_subdirectory("${JUCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE" EXCLUDE_FROM_ALL)
else()
    message(STATUS "LeDelai: fetching JUCE 9.0.7 from GitHub")
    include(FetchContent)

    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        9.0.7
        GIT_SHALLOW    TRUE)

    FetchContent_MakeAvailable(JUCE)
endif()

#===============================================================================
# Plug-in formats
#===============================================================================
set(LEDELAI_PLUGIN_FORMATS VST3 Standalone)

if (APPLE)
    list(APPEND LEDELAI_PLUGIN_FORMATS AU)
endif()

if (UNIX AND NOT APPLE AND LEDELAI_ENABLE_LV2)
    list(APPEND LEDELAI_PLUGIN_FORMATS LV2)
endif()

#===============================================================================
# Sources
#===============================================================================
set(LEDELAI_SOURCES
    Source/Parameters.cpp
    Source/dsp/DelayEngine.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/ui/Theme.cpp
    Source/ui/Knob.cpp
    Source/ui/ModeSwitch.cpp
    Source/ui/FootSwitch.cpp
    Source/ui/Led.cpp
    Source/ui/MainPanel.cpp)

set(LEDELAI_HEADERS
    Source/Parameters.h
    Source/Version.h
    Source/dsp/DelayEngine.h
    Source/PluginProcessor.h
    Source/PluginEditor.h
    Source/ui/Theme.h
    Source/ui/Knob.h
    Source/ui/ModeSwitch.h
    Source/ui/FootSwitch.h
    Source/ui/Led.h
    Source/ui/MainPanel.h)

#===============================================================================
# Embedded brand asset and typefaces
#===============================================================================
juce_add_binary_data(LeDelaiAssets
    HEADER_NAME LeDelaiAssets.h
    NAMESPACE   LeDelaiAssets
    SOURCES
        Assets/onctom_logo.png
        Assets/fonts/BarlowCondensed-Medium.ttf
        Assets/fonts/BarlowCondensed-SemiBold.ttf
        Assets/fonts/BarlowCondensed-SemiBoldItalic.ttf
        Assets/fonts/Quicksand_Bold.ttf
        Assets/fonts/Quicksand_Medium.ttf)

#===============================================================================
# Plug-in target
#===============================================================================
juce_add_plugin(LeDelai
    COMPANY_NAME              "oncTom"
    BUNDLE_ID                 "com.onctom.ledelai"
    PRODUCT_NAME              "LeDelai"
    PLUGIN_NAME               "LeDelai"
    DESCRIPTION               "Vintage analog-style delay with chorus and vibrato, inspired by a famous 70s analog delay pedal"
    VERSION                   ${PROJECT_VERSION}
    BUILD_VERSION             ${PROJECT_VERSION}
    PLUGIN_MANUFACTURER_CODE  Onct
    PLUGIN_CODE               Ldly
    IS_SYNTH                  FALSE
    IS_MIDI_EFFECT            FALSE
    NEEDS_MIDI_INPUT          FALSE
    NEEDS_MIDI_OUTPUT         FALSE
    VST3_CATEGORIES           "Fx|Delay"
    LV2URI                    "urn:onctom:ledelai"
    ICON_BIG                  "Assets/onctom_logo.png"
    ICON_SMALL                "Assets/onctom_logo.png"
    FORMATS                   ${LEDELAI_PLUGIN_FORMATS}
    COPY_PLUGIN_AFTER_BUILD   FALSE)

target_sources(LeDelai PRIVATE ${LEDELAI_SOURCES} ${LEDELAI_HEADERS})
target_include_directories(LeDelai PRIVATE Source)

target_compile_definitions(LeDelai PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0)

target_link_libraries(LeDelai
    PRIVATE
        LeDelaiAssets
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

#===============================================================================
# Developer tools
#===============================================================================
if (LEDELAI_BUILD_TOOLS)
    juce_add_console_app(LeDelaiPreview
        PRODUCT_NAME "LeDelaiPreview")

    target_sources(LeDelaiPreview PRIVATE
        Tools/PreviewRender.cpp
        ${LEDELAI_SOURCES}
        ${LEDELAI_HEADERS})

    target_include_directories(LeDelaiPreview PRIVATE Source)

    target_compile_definitions(LeDelaiPreview PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_REPORT_APP_USAGE=0
        JUCE_MODAL_LOOPS_PERMITTED=1)

    target_link_libraries(LeDelaiPreview
        PRIVATE
            LeDelaiAssets
            juce::juce_audio_utils
            juce::juce_gui_extra
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
endif()

if (LEDELAI_BUILD_TESTS)
    juce_add_console_app(LeDelaiTests
        PRODUCT_NAME "LeDelaiTests")

    target_sources(LeDelaiTests PRIVATE
        Tests/SmokeTests.cpp
        ${LEDELAI_SOURCES}
        ${LEDELAI_HEADERS})

    target_include_directories(LeDelaiTests PRIVATE Source)

    target_compile_definitions(LeDelaiTests PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_REPORT_APP_USAGE=0)

    target_link_libraries(LeDelaiTests
        PRIVATE
            LeDelaiAssets
            juce::juce_audio_utils
            juce::juce_gui_extra
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)

    enable_testing()
    add_test(NAME LeDelaiSmoke COMMAND LeDelaiTests)
endif()

#===============================================================================
# Install rules
#===============================================================================
# Plug-in artefacts live in the build tree under LeDelai_artefacts/ and are
# copied into DAW plug-in folders by the helper scripts in Scripts/.
