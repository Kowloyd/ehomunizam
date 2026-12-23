# ==============================================================================
#  EHOMUNIZAM – Magnetic Drum Echo
#  Root CMake build
# ==============================================================================
cmake_minimum_required (VERSION 3.22)

project (EHOMUNIZAM VERSION 1.0.0 LANGUAGES C CXX)

if (MSVC)
    # Sources are UTF-8 (comments contain non-ASCII characters).
    add_compile_options (/utf-8)
endif()


set (CMAKE_CXX_STANDARD 17)
set (CMAKE_CXX_STANDARD_REQUIRED ON)
set (CMAKE_CXX_EXTENSIONS OFF)
set_property (GLOBAL PROPERTY USE_FOLDERS ON)

option (EHO_BUILD_TESTS     "Build the JUCE-independent DSP engine tests"               ON)
option (EHO_BUILD_HOST_TEST "Build a console host that loads the built VST3 and tests it" OFF)
option (EHO_COPY_PLUGIN     "Copy the plugin to the system plugin folder after build"    OFF)

# ------------------------------------------------------------------------------
#  JUCE: use a local checkout if present (./JUCE or -DEHO_JUCE_DIR=...),
#  otherwise download the pinned release.
# ------------------------------------------------------------------------------
set (EHO_JUCE_VERSION "8.0.14")
set (EHO_JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/JUCE" CACHE PATH "Path to a JUCE checkout")

if (EXISTS "${EHO_JUCE_DIR}/CMakeLists.txt")
    message (STATUS "EHOMUNIZAM: using JUCE from ${EHO_JUCE_DIR}")
    add_subdirectory ("${EHO_JUCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE" EXCLUDE_FROM_ALL)
else()
    message (STATUS "EHOMUNIZAM: downloading JUCE ${EHO_JUCE_VERSION}")
    include (FetchContent)
    FetchContent_Declare (JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        ${EHO_JUCE_VERSION}
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable (JUCE)
endif()

# ------------------------------------------------------------------------------
#  Plugin
# ------------------------------------------------------------------------------
set (EHO_FORMATS VST3)
if (APPLE)
    list (APPEND EHO_FORMATS AU)
endif()
if (WIN32 OR APPLE)
    list (APPEND EHO_FORMATS Standalone)   # quick testing without a DAW
endif()

juce_add_plugin (Ehomunizam
    COMPANY_NAME                "EHOMUNIZAM"
    PRODUCT_NAME                "EHOMUNIZAM"
    VERSION                     ${PROJECT_VERSION}
    BUNDLE_ID                   "com.ehomunizam.magneticdrumecho"
    # IMPORTANT: these two codes identify the plugin in every DAW session.
    # Decide on them before the first release and never change them afterwards.
    PLUGIN_MANUFACTURER_CODE    Ehmz
    PLUGIN_CODE                 Mde1
    FORMATS                     ${EHO_FORMATS}
    IS_SYNTH                    FALSE
    # MIDI input is enabled from Phase 1 so that the plugin type never has to
    # change later (Drum Shake / Random MIDI triggers). On macOS this makes the
    # AU a "MIDI-controlled effect" (aumf), which Logic needs to route MIDI to it.
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           TRUE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    AU_MAIN_TYPE                kAudioUnitType_MusicEffect
    VST3_CATEGORIES             Fx Delay
    COPY_PLUGIN_AFTER_BUILD     ${EHO_COPY_PLUGIN})

set (EHO_PLUGIN_SOURCES
    Source/PluginProcessor.cpp
    Source/dsp/DrumEchoEngine.cpp
    Source/params/ParameterLayout.cpp
    Source/presets/FactoryPresetData.cpp
    Source/presets/PresetManager.cpp
    Source/presets/UserPresetStore.cpp
    Source/random/RandomEngine.cpp
    Source/midi/MidiMapping.cpp
    Source/gui/PanelLookAndFeel.cpp
    Source/gui/Controls.cpp
    Source/gui/Instruments.cpp
    Source/gui/HeadModule.cpp
    Source/gui/DrumDisplay.cpp
    Source/gui/PluginEditor.cpp)

target_sources (Ehomunizam PRIVATE ${EHO_PLUGIN_SOURCES})

target_include_directories (Ehomunizam PRIVATE Source)

juce_add_binary_data (EhoAssets SOURCES assets/logo_ivory.png)

target_compile_definitions (Ehomunizam PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_REPORT_APP_USAGE=0)

if (UNIX AND NOT APPLE)
    # Linux is only used for CI/testing; avoid optional X11 extension headers.
    target_compile_definitions (Ehomunizam PUBLIC JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0)
endif()

target_link_libraries (Ehomunizam
    PRIVATE
        EhoAssets
        juce::juce_audio_processors
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

if (WIN32 OR APPLE)
    # The Standalone wrapper needs audio device support.
    target_link_libraries (Ehomunizam PRIVATE juce::juce_audio_utils)
endif()

# ------------------------------------------------------------------------------
#  DSP engine tests (no JUCE)
# ------------------------------------------------------------------------------
if (EHO_BUILD_TESTS)
    enable_testing()
    add_executable (EhoEngineTests tests/EngineTests.cpp Source/dsp/DrumEchoEngine.cpp)
    target_include_directories (EhoEngineTests PRIVATE Source)
    add_test (NAME EhoEngineTests COMMAND EhoEngineTests)
endif()

# ------------------------------------------------------------------------------
#  Host smoke test: loads the built VST3 like a DAW would
# ------------------------------------------------------------------------------
if (EHO_BUILD_HOST_TEST)
    juce_add_console_app (EhoHostTest PRODUCT_NAME "EhoHostTest")
    # The processor/editor sources are compiled in as well, so that the editor
    # can be rendered to PNG without a DAW.
    target_sources (EhoHostTest PRIVATE tools/HostTest.cpp ${EHO_PLUGIN_SOURCES})
    target_include_directories (EhoHostTest PRIVATE Source)
    target_compile_definitions (EhoHostTest PRIVATE
        JucePlugin_Name="EHOMUNIZAM" JucePlugin_VersionString="${PROJECT_VERSION}" JUCE_MODAL_LOOPS_PERMITTED=1
        JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
        JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0)
    target_link_libraries (EhoHostTest PRIVATE
        EhoAssets juce::juce_audio_processors juce::juce_gui_basics
        juce::juce_recommended_config_flags)
    add_dependencies (EhoHostTest Ehomunizam_VST3)
endif()
