# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
cmake_minimum_required(VERSION 3.22)
project(GRM_MONOLITH VERSION 0.6.4 LANGUAGES C CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Choose the build type" FORCE)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(GRM_BUILD_TESTS "Build the GRMi Monolith test suite" ON)
# Link-time optimisation makes every link generate the code of the whole plugin and JUCE again: worth it for a
# release, too slow for a development build.
if(GRM_BUILD_TESTS)
    set(GRM_LTO_DEFAULT OFF)
else()
    set(GRM_LTO_DEFAULT ON)
endif()
# A development tool: each instance writes what its audio blocks cost (LoadTrace). Never in a release.
option(GRM_LOAD_TRACE "Write the load of the audio blocks to a file" OFF)
option(GRM_LTO "Link-time optimisation of the plugin (release builds)" ${GRM_LTO_DEFAULT})

include(FetchContent)

FetchContent_Declare(cppgrm
    GIT_REPOSITORY https://github.com/innermost47/cppgrm.git
    GIT_TAG        main
    GIT_SHALLOW    ON
)
FetchContent_MakeAvailable(cppgrm)

FetchContent_Declare(juce
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.15
    GIT_SHALLOW    ON
)
FetchContent_MakeAvailable(juce)

FetchContent_Declare(
    clap-juce-extensions
    GIT_REPOSITORY https://github.com/free-audio/clap-juce-extensions.git
    GIT_TAG main
)
FetchContent_MakeAvailable(clap-juce-extensions)

add_subdirectory(tools/lame)

# Only the standalone and its integration test need the SDK. Skip Link's own examples and tests.
FetchContent_Declare(ableton_link
    GIT_REPOSITORY https://github.com/Ableton/link.git
    GIT_TAG        Link-4.1.1
    GIT_SHALLOW    ON
    GIT_SUBMODULES modules/asio-standalone
    SOURCE_SUBDIR  include
)
FetchContent_MakeAvailable(ableton_link)
include("${ableton_link_SOURCE_DIR}/AbletonLinkConfig.cmake")

function(grm_add_link target)
    target_sources(${target} PRIVATE "${PROJECT_SOURCE_DIR}/src/core/midi/AbletonClock.cpp")
    target_link_libraries(${target} PRIVATE Ableton::Link)
    if(WIN32)
        link_pin_win32_winnt(${target})
        target_link_libraries(${target} PRIVATE ws2_32 iphlpapi)
    endif()
endfunction()

set(GRM_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND GRM_FORMATS AU)
elseif(UNIX AND NOT APPLE)
    list(APPEND GRM_FORMATS LV2)
endif()

juce_add_plugin(GrmMonolith
    COMPANY_NAME "InnerMost47"
    BUNDLE_ID "com.innermost47.grm-monolith"
    PLUGIN_MANUFACTURER_CODE GrmM
    PLUGIN_CODE GrmM
    FORMATS ${GRM_FORMATS}
    LV2URI "https://github.com/innermost47/grm-monolith"
    LV2_SHARED_LIBRARY_NAME "grm_monolith"
    IS_SYNTH TRUE
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "Monolith uses the selected audio inputs to mix and excite instruments."
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    PRODUCT_NAME "GRMi Monolith"
    DESCRIPTION "GRMi Monolith (powered by Global Relational Model)"
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/assets/app/icon.png" # drawn by tools/icons/app_icon.py
    ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/assets/app/icon-small.png"
    # the update check reads the GitHub API over HTTPS: on Linux only curl provides it
    NEEDS_CURL TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

clap_juce_extensions_plugin(TARGET GrmMonolith
    CLAP_ID "com.innermost47.grm-monolith"
    CLAP_FEATURES "instrument" "synthesizer"
)

target_compile_definitions(GrmMonolith PUBLIC
    JUCE_ASIO=$<PLATFORM_ID:Windows>
    JUCE_WEB_BROWSER=0
    GRM_LOAD_TRACE=$<BOOL:${GRM_LOAD_TRACE}>)

# Released as VST3 and never as VST2: the identifiers stay as they are, for the sessions already saved.
target_compile_definitions(GrmMonolith_VST3 PRIVATE JUCE_IGNORE_VST3_MISMATCHED_PARAMETER_ID_WARNING=1)
target_compile_definitions(GrmMonolith_Standalone PRIVATE JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP=1)
target_sources(GrmMonolith_Standalone PRIVATE src/StandaloneApp.cpp)
grm_add_link(GrmMonolith_Standalone)
if(APPLE)
    # JUCE's shared permission option would also add this description to the plug-ins.
    get_target_property(standalone_plist GrmMonolith_Standalone MACOSX_BUNDLE_INFO_PLIST)
    execute_process(COMMAND /usr/bin/plutil -replace NSLocalNetworkUsageDescription -string
        "Ableton Link discovers nearby music apps to synchronize tempo and playback."
        "${standalone_plist}" COMMAND_ERROR_IS_FATAL ANY)
endif()
target_include_directories(GrmMonolith_Standalone PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")

# Every icon in assets/icons is embedded: a new icon needs no CMake edit.
file(GLOB GRM_ICON_FILES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/assets/icons/*.svg")

file(GLOB GRM_FACTORY_FILES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/assets/presets/*.grmpreset")
file(GLOB GRM_DEMO_FILES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/assets/demos/*.grmdemo")
juce_add_binary_data(GrmMonolithBinaryData
    SOURCES
        assets/fonts/title.ttf
        assets/fonts/noto-bold.ttf
        assets/fonts/noto-italic.ttf
        assets/fonts/noto-regular.ttf
        assets/images/grm-equations.svg
        ${GRM_ICON_FILES}
        ${GRM_FACTORY_FILES}
        ${GRM_DEMO_FILES}
)

# Audio core shared by the plugin and the test suite (depends only on juce_core, juce_audio_basics and cppgrm).
set(GRM_CORE_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/engine/Engine.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/engine/TrackParts.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/engine/VoiceReadings.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/midi/KeyDelay.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/gestures/KnobGlide.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/engine/KeyboardVoices.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/engine/SpeakingKeys.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/simd/ModalKernels.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/simd/ModalKernelsWide.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/simd/AirKernels.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/simd/AirKernelsWide.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/simd/FoldKernels.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/simd/FoldKernelsWide.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/simd/WideProcessor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/projects/AppFolders.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/bodies/Bessel.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/drums/SnareBed.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/drums/SnareWires.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/drums/StrokeScale.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/projects/PresetLibrary.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/midi/InternalClock.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/midi/MidiRoutes.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/sequencer/SequencerPlayer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/rolls/PhrasePlayer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/rolls/sung/SungLine.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/rolls/sung/KeyTextKeeper.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/rolls/sung/KeyTexts.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/rolls/sung/MouthScribe.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/rolls/sung/SongText.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/rolls/sung/SungSheet.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/rolls/sung/SungTimes.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/rolls/sung/VoiceBrush.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/rolls/tongue/BolMaker.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/rolls/tongue/SongDicer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/rolls/tongue/SongRenewer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/rolls/tongue/SoundShares.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/rolls/tongue/TongueMaker.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/rolls/tongue/TongueSpelling.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/rolls/tongue/TongueStore.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/rolls/tongue/VerseMaker.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/rolls/tongue/WordCoiner.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/feel/answer/LiveStrokes.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/sequencer/Quantizer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/sequencer/tracks/TrackKeys.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/feel/FeelNetwork.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/rolls/PhraseBank.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/rolls/PhraseEdit.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/rolls/PhraseEvents.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/rolls/PhraseLine.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/rolls/RollLender.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/rolls/RollSwitch.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/rolls/BreathMarks.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/rolls/BreathFinder.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/rolls/SoundRolls.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/rolls/PhraseRecorder.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/rolls/PhraseTake.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/gestures/GestureShapes.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/gestures/GestureTargets.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/gestures/StepCurves.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/winds/PipeMembrane.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/models/rolls/Phrase.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/projects/SessionState.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/feel/FeelMigration.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/projects/ViewMemory.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/modules/ModuleInstrument.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/modules/InstrumentNames.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/gestures/KnobRests.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/midi/ScreenKeys.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/engine/LoadTrace.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/engine/LightMeter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/sequencer/StepScheduler.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/gestures/LfoGenerator.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/gestures/GestureRouting.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/engine/ModularVoice.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/bodies/Bell.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/bodies/NetworkSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/bodies/NoteMapSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/piano/PianoScaleSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/piano/PianoLossSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/strings/bridge/BridgeTuning.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/strings/StringIdentification.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/strings/StringSetSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/strings/StringLayout.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/strings/bridge/StringBridgeSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/strings/JawariContact.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/strings/sympathetic/TarabTuning.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/strings/sympathetic/TarabSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/strings/FreeWireSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/strings/WireLossSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/strings/sympathetic/ChikariSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/strings/sympathetic/ChikariStrings.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/winds/VocalSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/winds/Vowels.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/winds/SungBreath.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/strings/PluckSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/strings/Meend.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/sequencer/Metronome.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/mix/MixerChannels.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/strings/MeendSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/strings/sympathetic/TarabStrings.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/piano/HammerSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/piano/DamperSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/strings/FreeStrings.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/exciters/FeltHammer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/piano/SoundboardSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/strings/bridge/SharedBridge.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/modules/ModuleRig.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/engine/Seat.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/feel/answer/Groove.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/drums/HeadSpots.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/feel/answer/LiveRhythm.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/feel/answer/LiveEntry.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/feel/answer/LiveSolo.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/feel/answer/FeelExchange.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/feel/answer/Ornaments.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/rolls/Rolls.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/feel/answer/HandClock.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/feel/answer/StrokeTiming.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/feel/PocketEar.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/feel/PulseEar.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/feel/FigureEar.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/feel/FigureHold.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/feel/GaitEar.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/feel/AttackField.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/feel/FeelMirror.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/feel/answer/WrittenHands.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/feel/answer/FeelReplies.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/modules/PlaceSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/modules/PlayerHands.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/modules/PlayerPairs.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/feel/answer/StrokeParts.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/mix/Mixdown.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/bodies/BodyDesigns.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/bodies/BodySolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/bodies/SymmetricModes.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/strings/bridge/TableModes.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/strings/bridge/TableWoods.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/bodies/NoteScaling.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/modules/OpenCards.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/sequencer/tracks/OpenTracks.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/tuning/Tuning.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/tuning/TuningProfiles.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/mix/OutputStage.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/recording/MasterFeed.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/recording/TakeWriter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/recording/TakeNames.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/recording/TakeLibrary.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/recording/TakePlayer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/recording/TakeDeck.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/recording/TakeReader.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/recording/TakeStream.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/recording/finish/TruePeak.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/recording/finish/LoudnessMeter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/recording/finish/TakeFinisher.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/recording/finish/FinishedTake.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/recording/finish/FinishedPeaks.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/recording/finish/TakeLeveller.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/recording/finish/TakeMeasurer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/recording/finish/SoundFile.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/recording/finish/PcmFile.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/recording/finish/Mp3File.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/recording/finish/TakeExporter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/recording/TakeEdit.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/recording/TakeStore.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/recording/TakePeaks.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/recording/PeakLadder.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/recording/TakeResampler.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/mix/PanLaw.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/modules/ParameterRegistry.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/modules/ModuleControls.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/bodies/ResonatorBank.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/bodies/ModeTail.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/room/RoomDSP.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/room/RoomGeometry.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/room/keys/RoomKeyDesign.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/room/keys/RoomKeyRenderer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/room/Primes.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/room/RoomDecayDiffusion.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/room/AllpassDiffuser.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/room/absorption/AbsorptionFilter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/room/absorption/AirAbsorption.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/room/GraphicEqualizerDesign.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/room/RoomLossDesign.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/room/RoomAcoustics.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/room/absorption/RoomAbsorption.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/room/DelayBuffer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/room/GlidingTap.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/room/EarlyReflectionDesign.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/room/EarlyReflections.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/room/RoomDesignCache.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/scenes/SceneBank.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/sequencer/PatternBank.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/sequencer/PatternCue.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/sequencer/PatternHold.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/sequencer/PatternStore.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/dice/MelodyDraw.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/dice/AssemblyDraw.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/dice/DrawPlan.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/sequencer/HeardSteps.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/tuning/MusicalScales.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/models/sequencer/TrackPattern.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/sequencer/tracks/TrackBars.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/sequencer/StepEdit.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/scenes/SceneLauncher.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/projects/PresetState.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/scenes/SceneSounds.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/modules/InstrumentKnobs.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/sequencer/PatternInstruments.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/scenes/SceneSoundSync.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/scenes/SceneSoundSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/scenes/SceneSoundSwitch.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/room/RoomNetworkDesign.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/room/DirectPathDesign.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/room/absorption/SurfaceMaterialLibrary.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/engine/SolverThread.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/rolls/NoteFades.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/rolls/NoteTraits.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/strings/sympathetic/AnsweringThreads.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/bodies/SympatheticCoupling.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/bodies/MaterialLibrary.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/drums/DrumAir.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/drums/LoadedHead.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/drums/JingleCluster.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/winds/BreathHand.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/winds/FingerSlide.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/winds/Flutes.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/winds/AirForecast.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/winds/BreathBrush.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/winds/Lips.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/winds/Reeds.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/winds/HeldBreath.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/gestures/PhraseLane.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/drones/DroneHand.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/drones/DroneSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/winds/ReedTuner.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/exciters/CaneReed.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/winds/GluedFilm.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/drums/Drums.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/exciters/BowExciter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/exciters/ContactModel.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/exciters/ExciterRack.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/exciters/JetExciter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/exciters/LipsExciter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/Embouchure.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/exciters/PluckExciter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/exciters/ReedExciter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/exciters/ShakeExciter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/exciters/StrikeExciter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/exciters/StrikePulse.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/exciters/SungPitch.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/exciters/SustainEnvelope.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/exciters/VoiceExciter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/AirwayAcoustics.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/AirwayLoad.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/voice/Articulators.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/voice/AirTube.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/voice/Flutter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/voice/SlicedFolds.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/voice/Throat.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/speech/Decimator.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/speech/Diction.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/speech/Feeling.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/speech/Phrasing.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/speech/Nerves.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/speech/OpenMouth.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/speech/Speaker.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/speech/OrganNetwork.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/speech/SpokenSounds.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/speech/MouthTable.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/speech/MouthHand.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/speech/WordHand.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/speech/MouthStance.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/speech/MouthStrokes.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/speech/SyllableSigns.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/speech/WordReader.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/spelling/EnglishSpelling.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/spelling/FrenchSpelling.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/spelling/LetterRules.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/spelling/SyllableCutter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/speech/VowelMap.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/speech/Utterance.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/voice/Teeth.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/voice/FoldMuscles.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/HeadAirways.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/voice/Larynx.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/Ear.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/HesitantHand.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/Lungs.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/Musician.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/Nose.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/NasalValve.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/Inhalation.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/BreathVariety.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/ChestMuscles.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/voice/Turbulence.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/Mouth.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/Player.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/voice/SingerAirways.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/voice/VocalFolds.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/models/bodies/ExcitationContext.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/bodies/topologies/AirColumn.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/bodies/topologies/BarTopology.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/bodies/topologies/BellTopology.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/bodies/topologies/ClosedTubeTopology.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/bodies/topologies/ConeTopology.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/bodies/topologies/MembraneTopology.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/bodies/topologies/OpenTubeTopology.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/bodies/topologies/PlateMechanics.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/bodies/topologies/PlateTopology.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/bodies/topologies/StringTopology.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/bodies/topologies/TopologyRegistry.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/bodies/topologies/VocalTractTopology.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/models/sequencer/SequencerData.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/light/LightBoard.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/light/LogosLine.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/light/PetalCurve.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/light/PetalFigure.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/light/StrongModes.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/light/PitchColour.cpp
)

# These files are compiled for processors that take four doubles at once, and only run on them (src/core/simd). A property of a
# source belongs to a folder: each folder that compiles the core calls this.
function(grm_widen)
    if(MSVC AND CMAKE_SYSTEM_PROCESSOR MATCHES "AMD64|x86_64")
        set_source_files_properties("${PROJECT_SOURCE_DIR}/src/core/simd/ModalKernelsWide.cpp" "${PROJECT_SOURCE_DIR}/src/core/simd/AirKernelsWide.cpp" "${PROJECT_SOURCE_DIR}/src/core/simd/FoldKernelsWide.cpp" PROPERTIES COMPILE_OPTIONS "/arch:AVX")
    endif()
endfunction()
grm_widen()

target_sources(GrmMonolith PRIVATE
    ${GRM_CORE_SOURCES}
    src/core/modules/ApvtsParameterSource.cpp
    src/core/dice/DicePads.cpp
    src/core/feel/FeelReading.cpp
    src/core/sequencer/LoopWatch.cpp
    src/core/drums/DrumKit.cpp
    src/core/midi/MidiButtons.cpp
    src/core/midi/MidiLinks.cpp
    src/core/midi/MidiDeck.cpp
    src/core/midi/MidiSync.cpp
    src/core/midi/MidiPorts.cpp
    src/core/midi/MappingLibrary.cpp
    src/core/midi/lights/PadLampLibrary.cpp
    src/core/midi/lights/PadLights.cpp
    src/core/midi/lights/PadMessage.cpp
    src/core/midi/lights/PadWishes.cpp
    src/core/midi/MidiLearnManager.cpp
    src/core/strings/ModuleStrings.cpp
    src/core/dice/NoteDice.cpp
    src/core/feel/answer/LiveKeeper.cpp
    src/core/modules/PlayerLinks.cpp
    src/core/modules/SungKeys.cpp
    src/core/modules/KeptPlaces.cpp
    src/core/modules/PlayerSounds.cpp
    src/core/sequencer/RecordPad.cpp
    src/core/scenes/SceneLaunch.cpp
    src/core/sequencer/StepTake.cpp
    src/core/sequencer/tracks/TrackLaunch.cpp
    src/core/projects/PresetManager.cpp
    src/core/projects/ProjectContent.cpp
    src/core/projects/ProjectManager.cpp
    src/core/projects/ProjectBuilder.cpp
    src/core/projects/DemoSongs.cpp
    src/core/room/keys/RoomKeyLayouts.cpp
    src/core/room/keys/RoomKeyLibrary.cpp
    src/core/room/keys/RoomKeyPen.cpp
    src/core/projects/ProjectStarts.cpp
    src/core/projects/StandaloneSession.cpp
    src/core/modules/ModuleSounds.cpp
    src/core/projects/Preferences.cpp
    src/core/tuning/SharedTuning.cpp
    src/core/tuning/TuningLibrary.cpp
    src/core/sequencer/EditHistory.cpp
    src/core/gestures/GesturePreview.cpp
    src/core/gestures/GestureMoves.cpp
    src/PluginProcessor.cpp
    src/PluginEditor.cpp
    src/core/modules/InstrumentBuilder.cpp
    src/core/sequencer/SequencePreview.cpp
    src/core/sequencer/SequencerTake.cpp
    src/services/ReleaseVersion.cpp
    src/services/UpdateChecker.cpp
    src/widgets/knobs/AnalogSwitch.cpp
    src/light/WellLight.cpp
    src/light/TableRipple.cpp
    src/widgets/bodies/BodyMotion.cpp
    src/widgets/bodies/StringsMotion.cpp
    src/widgets/bodies/BodyView.cpp
    src/widgets/bodies/BreathPanel.cpp
    src/widgets/shell/Desk.cpp
    src/core/midi/ControllerInputs.cpp
    src/core/midi/ComputerKeys.cpp
    src/core/midi/KeyPlaces.cpp
    src/widgets/gestures/CurveRack.cpp
    src/widgets/gestures/CurveShapes.cpp
    src/widgets/sequencer/ClipTools.cpp
    src/widgets/sequencer/steps/StepSheet.cpp
    src/widgets/keys/ControllerMenu.cpp
    src/widgets/keys/ComputerKeysPill.cpp
    src/widgets/keys/LastKeyLabel.cpp
    src/widgets/keys/MidiRouteChoice.cpp
    src/widgets/shell/Deletion.cpp
    src/widgets/shell/DockGrip.cpp
    src/widgets/projects/FileQuestion.cpp
    src/widgets/projects/ProjectBar.cpp
    src/widgets/projects/ProjectFlow.cpp
    src/widgets/home/HomeAudio.cpp
    src/widgets/home/HomeDemos.cpp
    src/widgets/home/DemoLine.cpp
    src/widgets/home/HomeDisplay.cpp
    src/widgets/home/HomeFolders.cpp
    src/widgets/home/HomeMidi.cpp
    src/widgets/mapping/LampCard.cpp
    src/widgets/mapping/LampList.cpp
    src/widgets/mapping/LampMenu.cpp
    src/widgets/mapping/MappingCard.cpp
    src/widgets/mapping/MappingLine.cpp
    src/widgets/mapping/MappingList.cpp
    src/widgets/mapping/MappingMenu.cpp
    src/widgets/mapping/MappingNames.cpp
    src/widgets/mapping/MappingPanel.cpp
    src/widgets/mapping/MappingSpots.cpp
    src/widgets/mapping/MappingVeil.cpp
    src/widgets/mapping/RangeBar.cpp
    src/widgets/home/HomeSync.cpp
    src/widgets/home/HomePanel.cpp
    src/widgets/home/HomeProjects.cpp
    src/widgets/home/HomeRows.cpp
    src/widgets/home/RecentLine.cpp
    src/widgets/home/StartCard.cpp
    src/widgets/pads/PadGrid.cpp
    src/widgets/bodies/HeadMap.cpp
    src/widgets/bodies/DrawingHand.cpp
    src/widgets/bodies/DrumKeys.cpp
    src/widgets/keys/HeldKey.cpp
    src/widgets/rolls/NotePreview.cpp
    src/widgets/bodies/TarabBadge.cpp
    src/widgets/pads/PadEcho.cpp
    src/widgets/pads/PadKnobs.cpp
    src/widgets/pads/PadSettings.cpp
    src/widgets/sequencer/steps/StepPads.cpp
    src/widgets/pads/PadBoard.cpp
    src/widgets/shell/EquationsPanel.cpp
    src/widgets/modules/FocusPage.cpp
    src/widgets/gestures/GestureCircle.cpp
    src/widgets/gestures/GestureSlot.cpp
    src/widgets/gestures/GestureMoveList.cpp
    src/widgets/gestures/GestureMoveRow.cpp
    src/widgets/gestures/GesturePicker.cpp
    src/widgets/gestures/TargetSwitch.cpp
    src/widgets/shell/Popover.cpp
    src/widgets/gestures/GestureTabs.cpp
    src/widgets/gestures/GesturesPage.cpp
    src/widgets/feel/FeelBoard.cpp
    src/widgets/feel/FeelInputBlock.cpp
    src/widgets/feel/FeelMandala.cpp
    src/widgets/feel/FeelModuleBlock.cpp
    src/widgets/feel/FeelPage.cpp
    src/widgets/feel/FeelPetal.cpp
    src/widgets/feel/FeelPlan.cpp
    src/widgets/feel/InputHearing.cpp
    src/widgets/feel/InputPetal.cpp
    src/widgets/modules/ModulePetal.cpp
    src/style/MandalaInlay.cpp
    src/style/SoftOutline.cpp
    src/style/Inlay.cpp
    src/light/OrnamentFigure.cpp
    src/widgets/modules/ModuleDisc.cpp
    src/widgets/modules/ModuleFold.cpp
    src/widgets/shell/IconButton.cpp
    src/widgets/knobs/LearnMark.cpp
    src/widgets/sequencer/RecordMenu.cpp
    src/widgets/keys/MidiButtonMenu.cpp
    src/widgets/keys/KeyboardDock.cpp
    src/widgets/keys/KeyRangeSettings.cpp
    src/widgets/keys/KeyRanges.cpp
    src/widgets/keys/DroneMarks.cpp
    src/widgets/keys/MouthMarks.cpp
    src/widgets/keys/PianoKeys.cpp
    src/widgets/keys/KeyMarks.cpp
    src/widgets/knobs/KnobSheet.cpp
    src/widgets/mix/Fader.cpp
    src/widgets/mix/MixerStrip.cpp
    src/widgets/mix/StripDetail.cpp
    src/widgets/mix/LoadView.cpp
    src/widgets/sequencer/MetronomeView.cpp
    src/widgets/sequencer/SongPlaceView.cpp
    src/widgets/knobs/ParamButton.cpp
    src/widgets/bodies/ListensPanel.cpp
    src/widgets/projects/LookPage.cpp
    src/widgets/shell/MenuPill.cpp
    src/widgets/mix/MixerDock.cpp
    src/core/recording/MasterRecorder.cpp
    src/core/recording/TakeSession.cpp
    src/core/video/FilmClock.cpp
    src/core/video/FilmWriter.cpp
    src/core/video/FilmRecorder.cpp
    src/widgets/recording/RoundButton.cpp
    src/widgets/recording/RecordButton.cpp
    src/widgets/recording/FilmButton.cpp
    src/widgets/recording/LiveWave.cpp
    src/widgets/recording/TakeRow.cpp
    src/widgets/recording/TakeList.cpp
    src/widgets/recording/RecordMark.cpp
    src/widgets/recording/MasterPanel.cpp
    src/widgets/recording/TakeInk.cpp
    src/widgets/recording/TakeCanvas.cpp
    src/widgets/recording/TakeOverview.cpp
    src/widgets/recording/TakeTool.cpp
    src/widgets/recording/TakeTools.cpp
    src/widgets/recording/TakeFinish.cpp
    src/widgets/recording/ExportButton.cpp
    src/widgets/recording/ExportChoice.cpp
    src/widgets/recording/TakeDeletion.cpp
    src/widgets/recording/TakePage.cpp
    src/widgets/shell/Modal.cpp
    src/widgets/modules/ModuleCard.cpp
    src/widgets/bodies/VowelMenu.cpp
    src/widgets/modules/ModuleControlWatcher.cpp
    src/widgets/modules/ModuleFace.cpp
    src/widgets/modules/ModulePlace.cpp
    src/widgets/modules/ModulePowerSwitch.cpp
    src/widgets/modules/ModuleShelf.cpp
    src/widgets/modules/ModuleSoundButton.cpp
    src/widgets/dice/AssemblyDice.cpp
    src/widgets/bodies/MaterialMenu.cpp
    src/widgets/modules/ModuleTabs.cpp
    src/widgets/modules/ModuleViews.cpp
    src/widgets/modules/InstrumentName.cpp
    src/widgets/shell/NavRail.cpp
    src/widgets/shell/SideTip.cpp
    src/widgets/rolls/NoteGridPicker.cpp
    src/widgets/knobs/NumberDrag.cpp
    src/widgets/rolls/NoteTools.cpp
    src/widgets/modules/OverviewPage.cpp
    src/widgets/knobs/ParamControl.cpp
    src/widgets/knobs/ParamKnob.cpp
    src/widgets/knobs/ParamMenu.cpp
    src/widgets/feel/FeelOrnament.cpp
    src/widgets/knobs/ParamSwitch.cpp
    src/widgets/knobs/ParamValue.cpp
    src/widgets/sequencer/SceneSelector.cpp
    src/widgets/sequencer/SlotRow.cpp
    src/widgets/sequencer/SlotMenu.cpp
    src/widgets/sequencer/PatternKeys.cpp
    src/widgets/sequencer/PatternTools.cpp
    src/widgets/dice/KeyChoice.cpp
    src/widgets/dice/DrawMenu.cpp
    src/widgets/dice/RandomNotes.cpp
    src/widgets/rolls/phrase/PhraseSheet.cpp
    src/widgets/rolls/phrase/WaveWord.cpp
    src/widgets/rolls/phrase/PhraseBoard.cpp
    src/widgets/modules/PlayerButton.cpp
    src/widgets/rolls/phrase/PhraseRoll.cpp
    src/widgets/rolls/phrase/PhraseRollFlute.cpp
    src/widgets/rolls/phrase/PhraseRollWords.cpp
    src/widgets/rolls/voice/SingerPanel.cpp
    src/widgets/rolls/voice/SongField.cpp
    src/widgets/rolls/voice/SongDicePanel.cpp
    src/widgets/rolls/voice/SongKeys.cpp
    src/widgets/rolls/voice/SungKeysButton.cpp
    src/widgets/rolls/voice/SongLine.cpp
    src/widgets/rolls/voice/SongPage.cpp
    src/widgets/rolls/voice/VoicePanel.cpp
    src/widgets/rolls/voice/SyllableLine.cpp
    src/widgets/rolls/voice/VoiceTools.cpp
    src/widgets/rolls/voice/WordField.cpp
    src/widgets/rolls/phrase/PhraseCurve.cpp
    src/widgets/rolls/phrase/PhraseCurveHead.cpp
    src/widgets/rolls/phrase/PhraseAir.cpp
    src/widgets/rolls/phrase/PhraseAirHead.cpp
    src/widgets/rolls/phrase/PhraseKeys.cpp
    src/widgets/sequencer/QuantizePanel.cpp
    src/widgets/sequencer/QuantizePill.cpp
    src/widgets/knobs/ValueKnob.cpp
    src/widgets/rolls/phrase/PhraseEditor.cpp
    src/widgets/rolls/RollCard.cpp
    src/widgets/sequencer/tracks/TrackOff.cpp
    src/widgets/rolls/LanePhrase.cpp
    src/widgets/sequencer/tracks/TrackKnobs.cpp
    src/widgets/rolls/RollPicker.cpp
    src/widgets/rolls/FluteTools.cpp
    src/widgets/rolls/RollChoice.cpp
    src/widgets/rolls/StringsRoll.cpp
    src/style/RollSketch.cpp
    src/widgets/rolls/phrase/PhrasePainter.cpp
    src/widgets/projects/PresetBar.cpp
    src/widgets/room/RoomCard.cpp
    src/widgets/room/RoomKeyView.cpp
    src/widgets/room/RoomKeyLayoutLine.cpp
    src/widgets/room/RoomKeyLayoutMenu.cpp
    src/widgets/room/RoomKeySettings.cpp
    src/widgets/room/RoomPlan.cpp
    src/widgets/room/RoomZoom.cpp
    src/widgets/shell/RowList.cpp
    src/widgets/knobs/Segments.cpp
    src/widgets/sequencer/SequencerDock.cpp
    src/widgets/knobs/SwitchRow.cpp
    src/widgets/room/RoomPage.cpp
    src/widgets/sequencer/steps/StepCurveLanes.cpp
    src/widgets/sequencer/steps/StepHand.cpp
    src/widgets/sequencer/steps/StepPen.cpp
    src/widgets/sequencer/steps/StepEditor.cpp
    src/widgets/sequencer/LoopDial.cpp
    src/widgets/sequencer/tracks/LaneLoop.cpp
    src/widgets/rolls/LaneDrone.cpp
    src/widgets/knobs/ParamIcon.cpp
    src/widgets/knobs/ChoiceColumn.cpp
    src/widgets/knobs/IconWell.cpp
    src/widgets/keys/VoicingColumn.cpp
    src/widgets/keys/KeysColumn.cpp
    src/widgets/bodies/BreathColumn.cpp
    src/widgets/modules/SoundBrowser.cpp
    src/widgets/projects/SongStart.cpp
    src/widgets/visit/Visit.cpp
    src/widgets/visit/VisitCard.cpp
    src/widgets/visit/VisitScenes.cpp
    src/widgets/bodies/SympathyGraph.cpp
    src/widgets/modules/TemplateShelf.cpp
    src/widgets/sequencer/tracks/TrackLane.cpp
    src/widgets/sequencer/tracks/TrackGlance.cpp
    src/widgets/sequencer/tracks/TrackLine.cpp
    src/widgets/sequencer/tracks/TrackStack.cpp
    src/widgets/shell/FoldButton.cpp
    src/widgets/sequencer/tracks/TrackSwitches.cpp
    src/widgets/sequencer/TransportBar.cpp
    src/widgets/projects/LibraryMenu.cpp
    src/widgets/bodies/ResponseView.cpp
    src/widgets/keys/tuning/TuningColumn.cpp
    src/widgets/keys/tuning/SharedNote.cpp
    src/widgets/keys/tuning/TuningEvery.cpp
    src/widgets/keys/tuning/TuningRows.cpp
    src/widgets/keys/tuning/TuningShifts.cpp
    src/widgets/keys/tuning/TuningMenu.cpp
    src/widgets/keys/tuning/TuningScale.cpp
    src/widgets/gestures/WaveView.cpp
    src/widgets/pages/BodyPage.cpp
    src/widgets/pages/ChikariPage.cpp
    src/widgets/pages/DrumPage.cpp
    src/widgets/pages/DronesPage.cpp
    src/widgets/pages/KeysPage.cpp
    src/widgets/pages/MouthPage.cpp
    src/widgets/pages/ThroatPage.cpp
    src/widgets/pages/WordsPage.cpp
    src/widgets/speech/ConsonantTable.cpp
    src/widgets/speech/MouthFingers.cpp
    src/widgets/speech/MouthView.cpp
    src/widgets/speech/SoundChips.cpp
    src/widgets/speech/VowelBoard.cpp
    src/widgets/pages/ModulePages.cpp
    src/widgets/pages/SettingsPage.cpp
    src/widgets/pages/PageParts.cpp
    src/widgets/pages/SitarKeySet.cpp
    src/widgets/pages/SitarSection.cpp
    src/widgets/pages/SourcePage.cpp
    src/widgets/pages/StringCourseMenu.cpp
    src/widgets/pages/StringsPage.cpp
    src/widgets/pages/TarabPage.cpp
    src/widgets/pages/TarabStrip.cpp
    src/widgets/pages/TarabWire.cpp
    src/style/Assets.cpp
    src/style/BodySketch.cpp
    src/style/BrushStroke.cpp
    src/style/LiveMark.cpp
    src/style/BrushArc.cpp
    src/style/IconLibrary.cpp
    src/style/SketchShapes.cpp
    src/style/Skins.cpp
    src/style/Textures.cpp
    src/style/TuningTint.cpp
    src/style/bodies/BarDrawing.cpp
    src/style/bodies/BellDrawing.cpp
    src/style/bodies/InstrumentDrawing.cpp
    src/style/bodies/InstrumentPlan.cpp
    src/style/bodies/Strand.cpp
    src/style/bodies/TableVeins.cpp
    src/style/bodies/MembraneDrawing.cpp
    src/style/bodies/HeadPlan.cpp
    src/style/bodies/MouthDrawing.cpp
    src/style/bodies/PlateDrawing.cpp
    src/style/bodies/StringDrawing.cpp
    src/style/bodies/TubeDrawing.cpp
)

target_include_directories(GrmMonolith PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    ${cppgrm_SOURCE_DIR}
)

target_link_libraries(GrmMonolith PRIVATE
    grm_lame
    juce::juce_audio_utils
    juce::juce_audio_processors
    cppgrm
    GrmMonolithBinaryData
PUBLIC
    juce::juce_recommended_config_flags
)
if(GRM_LTO)
    target_link_libraries(GrmMonolith PUBLIC juce::juce_recommended_lto_flags)
endif()

juce_generate_juce_header(GrmMonolith)

# What films the window is the system's own. Some editions of Windows come without it: it is only looked for when a film is asked for.
if(WIN32)
    set(GRM_FILM_SOURCES
        src/core/video/windows/WindowEye.cpp
        src/core/video/windows/Mp4Writer.cpp
        src/core/video/windows/Mp4Whole.cpp
        src/core/video/windows/WindowFilmWindows.cpp)
    target_sources(GrmMonolith PRIVATE ${GRM_FILM_SOURCES})
    # C++20: what Windows offers to C++ needs its coroutines, and no longer finds the older ones in a recent compiler
    set_source_files_properties(${GRM_FILM_SOURCES} PROPERTIES SKIP_PRECOMPILE_HEADERS ON COMPILE_OPTIONS /std:c++20)
    target_link_libraries(GrmMonolith PUBLIC d3d11 dxgi dxguid mfplat mfreadwrite mfuuid dwmapi runtimeobject delayimp)
    target_link_options(GrmMonolith PUBLIC /DELAYLOAD:mfplat.dll /DELAYLOAD:mfreadwrite.dll)
else()
    target_sources(GrmMonolith PRIVATE src/core/video/WindowFilmNone.cpp)
endif()

# JUCE is read once for all the files, more than half of what each of them takes to compile. Not where it is not tried (GCC, Clang): there
# each file reads what it says it needs, which is also what the engine tests do everywhere.
option(GRM_PRECOMPILE "Read the JUCE headers once for all the files of the plugin" ${MSVC})
if(GRM_PRECOMPILE)
    target_precompile_headers(GrmMonolith PRIVATE $<$<COMPILE_LANGUAGE:CXX>:<JuceHeader.h$<ANGLE-R>>)
    file(GLOB GRM_JUCE_SOURCES "${JUCE_SOURCE_DIR}/modules/*/*.cpp") # they set JUCE up for themselves
    set_source_files_properties(${GRM_JUCE_SOURCES}
        "${PROJECT_SOURCE_DIR}/src/core/simd/ModalKernelsWide.cpp" "${PROJECT_SOURCE_DIR}/src/core/simd/AirKernelsWide.cpp" "${PROJECT_SOURCE_DIR}/src/core/simd/FoldKernelsWide.cpp" # for another processor
        PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
endif()

if(GRM_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
