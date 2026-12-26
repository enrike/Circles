# Clinamen — ixi audio. SPDX-License-Identifier: GPL-3.0-or-later
cmake_minimum_required(VERSION 3.22)

# macOS: minimum version (CI builds a universal binary with -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64")
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")
# Windows: static C++ runtime (no Visual C++ redistributable needed)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project(Clinamen VERSION 0.1.0 LANGUAGES C CXX)

# The name and the codes of the plugin, only here (docs/DECISIONS.md, "Port notes"). They cannot change after the first
# public version: a DAW finds the plugin by them.
set(CLINAMEN_NAME        "Clinamen")
set(CLINAMEN_PLUGIN_CODE Clnm)          # PROVISIONAL: ask the owner before the first public version
set(CLINAMEN_BUNDLE_ID   "net.ixi-audio.clinamen")
set(CLINAMEN_LV2URI      "https://www.ixi-audio.net/plugins/clinamen")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE 9.0.6 (AGPLv3 for open-source projects, compatible with Clinamen's GPLv3).
# A local checkout: -DJUCE_DIR=/path/to/JUCE, otherwise it is downloaded.
set(JUCE_DIR "" CACHE PATH "Path to a local JUCE checkout (optional)")
if(JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        9.0.6
        GIT_SHALLOW    ON)
    FetchContent_MakeAvailable(JUCE)
endif()

# Formats: Standalone + VST3 + LV2, AU on macOS (as Lauki; ixi-juce-guide §2).
set(CLINAMEN_FORMATS Standalone VST3 LV2)
if(APPLE)
    list(APPEND CLINAMEN_FORMATS AU)
endif()

juce_add_plugin(Clinamen
    PRODUCT_NAME                 "${CLINAMEN_NAME}"
    COMPANY_NAME                 "ixi audio"
    COMPANY_WEBSITE              "https://www.ixi-audio.net"
    BUNDLE_ID                    ${CLINAMEN_BUNDLE_ID}
    PLUGIN_MANUFACTURER_CODE     Ixia
    PLUGIN_CODE                  ${CLINAMEN_PLUGIN_CODE}
    FORMATS                      ${CLINAMEN_FORMATS}
    IS_SYNTH                     TRUE
    NEEDS_MIDI_INPUT             TRUE     # unused for now (what MIDI does is not decided); keeps it an instrument in every host
    NEEDS_MIDI_OUTPUT            FALSE
    IS_MIDI_EFFECT               FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS  TRUE
    MICROPHONE_PERMISSION_ENABLED TRUE    # SAMPLING records the audio input (Standalone on macOS)
    MICROPHONE_PERMISSION_TEXT   "${CLINAMEN_NAME} records the audio input when you sample a sound."
    VST3_CATEGORIES              Instrument Synth
    AU_MAIN_TYPE                 kAudioUnitType_MusicDevice
    LV2URI                       ${CLINAMEN_LV2URI}
    COPY_PLUGIN_AFTER_BUILD      FALSE)

juce_generate_juce_header(Clinamen)

set(CLINAMEN_SOURCES
    plugin/Source/dsp/Engine.cpp
    plugin/Source/dsp/EngineControl.cpp
    plugin/Source/dsp/Plate.cpp
    plugin/Source/Model.cpp
    plugin/Source/ModelSessions.cpp
    plugin/Source/SampleRecorder.cpp
    plugin/Source/PluginProcessor.cpp
    plugin/Source/PluginEditor.cpp
    plugin/Source/ui/TopBar.cpp
    plugin/Source/ui/FieldComponent.cpp
    plugin/Source/ui/PadDrawing.cpp
    plugin/Source/ui/Sand.cpp
    plugin/Source/ui/Guides.cpp
    plugin/Source/ui/Card.cpp
    plugin/Source/ui/CardStack.cpp
    plugin/Source/ui/PanelCards.cpp
    plugin/Source/ui/HelpOverlay.cpp
    plugin/Source/ixi/standalone/FullScreen.cpp)
# own Standalone app (Options menu = Audio/MIDI Settings only); compiles to nothing outside the Standalone
target_sources(Clinamen PRIVATE ${CLINAMEN_SOURCES} plugin/Source/StandaloneApp.cpp)
target_include_directories(Clinamen PRIVATE plugin/Source)

# the logo and the four presets of the Session menu (their names are their ids in the saved states: never rename them)
juce_add_binary_data(ClinamenAssets SOURCES plugin/Resources/ixi_logo.png
    "presets/1 Calm.json" "presets/2 Rhythm.json" "presets/3 Melody.json" "presets/4 Extreme.json")

set(CLINAMEN_DEFINITIONS
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_USE_MP3AUDIOFORMAT=1
    JUCE_USE_FLAC=1
    JUCE_USE_OGGVORBIS=1
    JUCE_REPORT_APP_USAGE=0
    CLINAMEN_VERSION="${PROJECT_VERSION}")   # shown next to the title (same as the tag, see CLAUDE.md)
target_compile_definitions(Clinamen PUBLIC ${CLINAMEN_DEFINITIONS} JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP=1)
# Linux Standalone: JACK as well as ALSA (ixi-juce-guide §4). JUCE loads libjack at run time.
if(UNIX AND NOT APPLE)
    target_compile_definitions(Clinamen PUBLIC JUCE_JACK=1)
endif()

target_link_libraries(Clinamen
    PRIVATE
        ClinamenAssets
        juce::juce_audio_utils
        juce::juce_audio_formats
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

if(MSVC)
    target_compile_options(Clinamen PRIVATE /utf-8)
endif()

# ---------------------------------------------------------------------------
# Tests (ctest; the GUI ones need an X server on Linux: xvfb-run + openbox, see scripts/run-gui-tests.sh)
# ---------------------------------------------------------------------------
option(CLINAMEN_BUILD_TESTS "Build the tests" ON)
if(CLINAMEN_BUILD_TESTS)
    enable_testing()

    # Engine tests: the pure DSP (no JUCE), at 44.1 / 48 / 96 kHz
    # (the C++ engine against the web's: plugin/tests/web/README.md)
    add_executable(clinamen_engine_tests plugin/tests/engine_tests.cpp plugin/tests/reference_tests.cpp
        plugin/Source/dsp/Engine.cpp plugin/Source/dsp/EngineControl.cpp plugin/Source/dsp/Plate.cpp)
    target_include_directories(clinamen_engine_tests PRIVATE plugin/Source)
    find_package(Threads REQUIRED)
    target_link_libraries(clinamen_engine_tests PRIVATE Threads::Threads)
    target_compile_definitions(clinamen_engine_tests PRIVATE CLINAMEN_REFERENCE_DIR="${CMAKE_SOURCE_DIR}/plugin/tests/web/reference")
    add_test(NAME engine_44k COMMAND clinamen_engine_tests 44100)
    add_test(NAME engine_48k COMMAND clinamen_engine_tests 48000)
    add_test(NAME engine_96k COMMAND clinamen_engine_tests 96000)

    # Plugin tests: the real processor + model + editor (inside a JUCEApplication)
    juce_add_gui_app(clinamen_plugin_tests PRODUCT_NAME "clinamen_plugin_tests")
    juce_generate_juce_header(clinamen_plugin_tests)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang" AND NOT MSVC AND CMAKE_BUILD_TYPE STREQUAL "Release")
        target_compile_options(clinamen_plugin_tests PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-Werror=frame-larger-than=200000>)     # Windows gives 1 MB of stack (guide)
    endif()
    target_sources(clinamen_plugin_tests PRIVATE plugin/tests/plugin_tests.cpp plugin/tests/field_tests.cpp plugin/tests/panel_tests.cpp plugin/tests/session_tests.cpp plugin/tests/media_tests.cpp ${CLINAMEN_SOURCES})
    target_include_directories(clinamen_plugin_tests PRIVATE plugin/Source)
    target_compile_definitions(clinamen_plugin_tests PRIVATE ${CLINAMEN_DEFINITIONS}
        JUCE_STANDALONE_APPLICATION=1 JucePlugin_Name="${CLINAMEN_NAME}" JucePlugin_VersionString="${PROJECT_VERSION}"
        CLINAMEN_REFERENCE="${CMAKE_CURRENT_SOURCE_DIR}/plugin/tests/web/reference")
    target_link_libraries(clinamen_plugin_tests PRIVATE ClinamenAssets
        juce::juce_audio_utils juce::juce_audio_formats
        juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
    add_test(NAME plugin_tests COMMAND clinamen_plugin_tests)

    # Host tests: a JUCE host loads the built VST3 and LV2 binaries like a DAW
    juce_add_gui_app(clinamen_host_tests PRODUCT_NAME "clinamen_host_tests")
    target_sources(clinamen_host_tests PRIVATE plugin/tests/host_tests.cpp)
    target_compile_definitions(clinamen_host_tests PRIVATE
        JUCE_PLUGINHOST_VST3=1 JUCE_PLUGINHOST_LV2=1 JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(clinamen_host_tests PRIVATE
        juce::juce_audio_processors juce::juce_audio_formats juce::juce_gui_basics
        juce::juce_recommended_config_flags)
    add_dependencies(clinamen_host_tests Clinamen_VST3 Clinamen_LV2)
    add_test(NAME host_vst3_lv2 COMMAND clinamen_host_tests
        "${CLINAMEN_NAME}"
        "$<GENEX_EVAL:$<TARGET_PROPERTY:Clinamen_VST3,JUCE_PLUGIN_ARTEFACT_FILE>>"
        "$<GENEX_EVAL:$<TARGET_PROPERTY:Clinamen_LV2,JUCE_PLUGIN_ARTEFACT_FILE>>")
endif()
