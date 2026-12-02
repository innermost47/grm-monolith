# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
cmake_minimum_required(VERSION 3.17)
project(GRM_MONOLITH VERSION 0.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

FetchContent_Declare(cppgrm
    GIT_REPOSITORY https://github.com/innermost47/cppgrm.git
    GIT_TAG        main
    GIT_SHALLOW    ON
)
FetchContent_MakeAvailable(cppgrm)

FetchContent_Declare(juce
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    ON
)
FetchContent_MakeAvailable(juce)

juce_add_plugin(GrmMonolith
    COMPANY_NAME "InnerMost47"
    PLUGIN_MANUFACTURER_CODE GrmM
    PLUGIN_CODE GrmM
    FORMATS VST3 Standalone
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    PRODUCT_NAME "GRM Monolith"
)

    juce_add_binary_data(GrmMonolithBinaryData
        SOURCES
            assets/fonts/michroma.ttf
            assets/fonts/noto-bold.ttf
            assets/fonts/noto-italic.ttf
            assets/fonts/noto-regular.ttf
            assets/images/grm-equations.svg
            assets/icons/arpeggio.svg
            assets/icons/arrow-clockwise.svg
            assets/icons/arrow-counter-clockwise.svg
            assets/icons/arrows-clockwise.svg
            assets/icons/caret-down.svg
            assets/icons/caret-left.svg
            assets/icons/caret-right.svg
            assets/icons/caret-up.svg
            assets/icons/clipboard.svg
            assets/icons/copy-simple.svg
            assets/icons/copy.svg
            assets/icons/crosshair.svg
            assets/icons/eraser.svg
            assets/icons/export.svg
            assets/icons/file-plus.svg
            assets/icons/floppy-disk.svg
            assets/icons/ghost.svg
            assets/icons/headphones.svg
            assets/icons/minus.svg
            assets/icons/music-notes.svg
            assets/icons/play.svg
            assets/icons/plus.svg
            assets/icons/speaker-slash.svg
            assets/icons/stop.svg
            assets/icons/strum.svg
            assets/icons/steps-clone.svg
            assets/icons/steps-vary.svg
            assets/icons/steps-dice.svg
            assets/icons/loop.svg
            assets/icons/corners-out.svg
            assets/icons/trash.svg
    )

# Audio core shared by the plugin and the test suite (depends only on juce_core, juce_audio_basics and cppgrm).
set(GRM_CORE_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/Engine.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/FactoryPresetLibrary.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/InternalClock.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/SequencerPlayer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/SessionState.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/StepScheduler.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/LfoGenerator.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/ModularVoice.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/NetworkSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/OutputStage.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/PanLaw.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/ParameterRegistry.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/ResonatorBank.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/RoomDSP.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/SolverThread.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/SympatheticCoupling.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/MaterialLibrary.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/exciters/BowExciter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/exciters/ContactModel.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/exciters/ExciterRack.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/exciters/JetExciter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/exciters/PluckExciter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/exciters/ReedExciter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/exciters/ShakeExciter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/exciters/StrikeExciter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/exciters/StrikePulse.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/exciters/SustainEnvelope.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/exciters/VoiceExciter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/models/ExcitationContext.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/topologies/AirColumn.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/topologies/BarTopology.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/topologies/BellTopology.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/topologies/ClosedTubeTopology.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/topologies/ConeTopology.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/topologies/MembraneTopology.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/topologies/OpenTubeTopology.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/topologies/PlateMechanics.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/topologies/PlateTopology.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/topologies/StringTopology.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/topologies/TopologyRegistry.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/topologies/VocalTractTopology.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/models/SequencerData.cpp
)

target_sources(GrmMonolith PRIVATE
    ${GRM_CORE_SOURCES}
    src/core/ApvtsParameterSource.cpp
    src/core/MidiLearnManager.cpp
    src/core/PresetManager.cpp
    src/PluginProcessor.cpp
    src/PluginEditor.cpp
    src/widgets/IconButton.cpp
    src/widgets/MixerPanel.cpp
    src/widgets/PresetBar.cpp
    src/widgets/VuMeter.cpp
    src/style/Assets.cpp
    src/style/IconLibrary.cpp
)

target_include_directories(GrmMonolith PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    ${cppgrm_SOURCE_DIR}
)

target_link_libraries(GrmMonolith PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_processors
    cppgrm
    GrmMonolithBinaryData
)

juce_generate_juce_header(GrmMonolith)

option(GRM_BUILD_TESTS "Build the GRM Monolith test suite" ON)
if(GRM_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()