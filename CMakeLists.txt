# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
cmake_minimum_required(VERSION 3.17)
project(GRM_MONOLITH VERSION 0.1.0 LANGUAGES C CXX)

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

target_sources(GrmMonolith PRIVATE
    src/PluginProcessor.cpp
    src/PluginProcessor.h
    src/PluginEditor.cpp
    src/SolverThread.hpp
    src/Mailbox.hpp
    src/core/engine.hpp
    src/core/networks.hpp
    src/core/MidiLearn.hpp
    src/models/model.hpp
    src/models/parameters.hpp
    src/widgets/IconButton.cpp
    src/widgets/Sequencer.hpp
    src/style/Theme.hpp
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