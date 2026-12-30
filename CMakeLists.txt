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
    target_sources(${target} PRIVATE "${PROJECT_SOURCE_DIR}/src/core/AbletonClock.cpp")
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
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/Engine.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/KeyDelay.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/KnobGlide.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/KeyboardVoices.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/simd/ModalKernels.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/simd/ModalKernelsWide.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/AppFolders.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/Bessel.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/SnareBed.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/SnareWires.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/StrokeScale.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/PresetLibrary.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/InternalClock.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/MidiRoutes.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/SequencerPlayer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/PhrasePlayer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/LiveStrokes.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/Quantizer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/TrackKeys.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/FeelNetwork.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/PhraseBank.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/PhraseEdit.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/PhraseEvents.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/PhraseLine.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/RollLender.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/RollSwitch.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/PhraseRecorder.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/PhraseTake.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/GestureShapes.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/GestureTargets.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/StepCurves.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/PipeMembrane.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/models/Phrase.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/SessionState.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/FeelMigration.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/ViewMemory.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/ModuleInstrument.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/InstrumentNames.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/KnobRests.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/ScreenKeys.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/LoadTrace.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/LightMeter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/StepScheduler.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/LfoGenerator.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/GestureRouting.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/ModularVoice.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/Bell.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/NetworkSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/NoteMapSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/PianoScaleSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/PianoLossSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/BridgeTuning.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/StringIdentification.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/StringSetSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/StringLayout.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/StringBridgeSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/JawariContact.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/TarabTuning.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/TarabSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/FreeWireSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/WireLossSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/ChikariSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/ChikariStrings.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/VocalSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/PluckSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/Meend.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/Metronome.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/MixerChannels.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/MeendSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/TarabStrings.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/HammerSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/DamperSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/FreeStrings.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/exciters/FeltHammer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/SoundboardSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/SharedBridge.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/ModuleRig.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/Seat.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/Groove.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/HeadSpots.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/LiveRhythm.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/LiveEntry.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/Ornaments.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/Rolls.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/HandClock.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/StrokeTiming.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/PocketEar.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/PulseEar.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/FigureEar.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/FigureHold.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/GaitEar.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/FeelMirror.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/WrittenHands.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/PlaceSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/PlayerHands.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/PlayerPairs.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/StrokeParts.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/Mixdown.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/BodyDesigns.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/BodySolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/SymmetricModes.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/TableModes.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/TableWoods.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/NoteScaling.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/OpenCards.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/OpenTracks.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/Tuning.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/TuningProfiles.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/OutputStage.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/PanLaw.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/ParameterRegistry.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/ModuleControls.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/ResonatorBank.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/RoomDSP.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/RoomGeometry.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/RoomKeyDesign.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/RoomKeyRenderer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/Primes.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/RoomDecayDiffusion.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/AllpassDiffuser.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/AbsorptionFilter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/AirAbsorption.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/GraphicEqualizerDesign.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/RoomLossDesign.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/RoomAcoustics.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/RoomAbsorption.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/DelayBuffer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/GlidingTap.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/EarlyReflectionDesign.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/EarlyReflections.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/RoomDesignCache.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/SceneBank.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/PatternBank.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/PatternCue.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/PatternHold.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/PatternStore.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/MelodyDraw.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/AssemblyDraw.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/DrawPlan.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/HeardSteps.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/MusicalScales.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/models/TrackPattern.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/TrackBars.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/StepEdit.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/SceneLauncher.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/PresetState.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/SceneSounds.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/InstrumentKnobs.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/PatternInstruments.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/SceneSoundSync.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/SceneSoundSolver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/SceneSoundSwitch.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/RoomNetworkDesign.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/DirectPathDesign.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/SurfaceMaterialLibrary.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/SolverThread.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/NoteFades.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/NoteTraits.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/AnsweringThreads.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/SympatheticCoupling.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/MaterialLibrary.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/DrumAir.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/LoadedHead.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/JingleCluster.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/Flutes.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/Drums.cpp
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
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/Articulators.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/FoldMuscles.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/HeadAirways.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/Larynx.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/Ear.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/Lungs.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/Nose.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/NasalValve.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/Inhalation.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/BreathVariety.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/ChestMuscles.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/Turbulence.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/Mouth.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/Player.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/SingerAirways.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/player/VocalFolds.cpp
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
    ${CMAKE_CURRENT_SOURCE_DIR}/src/light/LightBoard.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/light/LogosLine.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/light/PetalCurve.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/light/PetalFigure.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/light/StrongModes.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/light/PitchColour.cpp
)

# One file is compiled for processors that take four doubles at once, and only runs on them (src/core/simd). A property of a
# source belongs to a folder: each folder that compiles the core calls this.
function(grm_widen)
    if(MSVC AND CMAKE_SYSTEM_PROCESSOR MATCHES "AMD64|x86_64")
        set_source_files_properties("${PROJECT_SOURCE_DIR}/src/core/simd/ModalKernelsWide.cpp" PROPERTIES COMPILE_OPTIONS "/arch:AVX")
    endif()
endfunction()
grm_widen()

target_sources(GrmMonolith PRIVATE
    ${GRM_CORE_SOURCES}
    src/core/ApvtsParameterSource.cpp
    src/core/DicePads.cpp
    src/core/FeelReading.cpp
    src/core/LoopWatch.cpp
    src/core/DrumKit.cpp
    src/core/MidiButtons.cpp
    src/core/MidiDeck.cpp
    src/core/MidiSync.cpp
    src/core/MidiLearnManager.cpp
    src/core/ModuleStrings.cpp
    src/core/NoteDice.cpp
    src/core/LiveKeeper.cpp
    src/core/PlayerLinks.cpp
    src/core/PlayerSounds.cpp
    src/core/RecordPad.cpp
    src/core/SceneLaunch.cpp
    src/core/StepTake.cpp
    src/core/TrackLaunch.cpp
    src/core/PresetManager.cpp
    src/core/ProjectContent.cpp
    src/core/ProjectManager.cpp
    src/core/ProjectBuilder.cpp
    src/core/DemoSongs.cpp
    src/core/RoomKeyLayouts.cpp
    src/core/RoomKeyLibrary.cpp
    src/core/RoomKeyPen.cpp
    src/core/ProjectStarts.cpp
    src/core/ModuleSounds.cpp
    src/core/Preferences.cpp
    src/core/TuningLibrary.cpp
    src/core/EditHistory.cpp
    src/core/GesturePreview.cpp
    src/core/GestureMoves.cpp
    src/PluginProcessor.cpp
    src/PluginEditor.cpp
    src/core/InstrumentBuilder.cpp
    src/core/SequencePreview.cpp
    src/core/SequencerTake.cpp
    src/services/ReleaseVersion.cpp
    src/services/UpdateChecker.cpp
    src/widgets/AnalogSwitch.cpp
    src/light/WellLight.cpp
    src/light/TableRipple.cpp
    src/widgets/BodyMotion.cpp
    src/widgets/StringsMotion.cpp
    src/widgets/BodyView.cpp
    src/widgets/BreathPanel.cpp
    src/widgets/Desk.cpp
    src/core/ControllerInputs.cpp
    src/widgets/CurveRack.cpp
    src/widgets/CurveShapes.cpp
    src/widgets/ClipTools.cpp
    src/widgets/StepSheet.cpp
    src/widgets/ControllerMenu.cpp
    src/widgets/LastKeyLabel.cpp
    src/widgets/MidiRouteChoice.cpp
    src/widgets/Deletion.cpp
    src/widgets/DockGrip.cpp
    src/widgets/FileQuestion.cpp
    src/widgets/ProjectBar.cpp
    src/widgets/ProjectFlow.cpp
    src/widgets/home/HomeAudio.cpp
    src/widgets/home/HomeDemos.cpp
    src/widgets/home/DemoLine.cpp
    src/widgets/home/HomeDisplay.cpp
    src/widgets/home/HomeFolders.cpp
    src/widgets/home/HomeMidi.cpp
    src/widgets/home/HomeSync.cpp
    src/widgets/home/HomePanel.cpp
    src/widgets/home/HomeProjects.cpp
    src/widgets/home/HomeRows.cpp
    src/widgets/home/RecentLine.cpp
    src/widgets/home/StartCard.cpp
    src/widgets/PadGrid.cpp
    src/widgets/HeadMap.cpp
    src/widgets/DrawingHand.cpp
    src/widgets/DrumKeys.cpp
    src/widgets/HeldKey.cpp
    src/widgets/NotePreview.cpp
    src/widgets/TarabBadge.cpp
    src/widgets/PadEcho.cpp
    src/widgets/PadKnobs.cpp
    src/widgets/PadSettings.cpp
    src/widgets/StepPads.cpp
    src/widgets/PadBoard.cpp
    src/widgets/EquationsPanel.cpp
    src/widgets/FocusPage.cpp
    src/widgets/GestureCircle.cpp
    src/widgets/GestureSlot.cpp
    src/widgets/GestureMoveList.cpp
    src/widgets/GestureMoveRow.cpp
    src/widgets/GesturePicker.cpp
    src/widgets/TargetSwitch.cpp
    src/widgets/Popover.cpp
    src/widgets/GestureTabs.cpp
    src/widgets/GesturesPage.cpp
    src/widgets/FeelBoard.cpp
    src/widgets/FeelInputBlock.cpp
    src/widgets/FeelMandala.cpp
    src/widgets/FeelModuleBlock.cpp
    src/widgets/FeelPage.cpp
    src/widgets/FeelPetal.cpp
    src/widgets/FeelPlan.cpp
    src/widgets/InputHearing.cpp
    src/widgets/InputPetal.cpp
    src/widgets/ModulePetal.cpp
    src/style/MandalaInlay.cpp
    src/style/SoftOutline.cpp
    src/style/Inlay.cpp
    src/light/OrnamentFigure.cpp
    src/widgets/ModuleDisc.cpp
    src/widgets/ModuleFold.cpp
    src/widgets/IconButton.cpp
    src/widgets/LearnMark.cpp
    src/widgets/RecordMenu.cpp
    src/widgets/MidiButtonMenu.cpp
    src/widgets/KeyboardDock.cpp
    src/widgets/KeyRangeSettings.cpp
    src/widgets/KeyRanges.cpp
    src/widgets/PianoKeys.cpp
    src/widgets/KnobSheet.cpp
    src/widgets/Fader.cpp
    src/widgets/MixerStrip.cpp
    src/widgets/StripDetail.cpp
    src/widgets/LoadView.cpp
    src/widgets/MetronomeView.cpp
    src/widgets/SongPlaceView.cpp
    src/widgets/ParamButton.cpp
    src/widgets/ListensPanel.cpp
    src/widgets/LookPage.cpp
    src/widgets/MenuPill.cpp
    src/widgets/MixerDock.cpp
    src/widgets/Modal.cpp
    src/widgets/ModuleCard.cpp
    src/widgets/ModuleControlWatcher.cpp
    src/widgets/ModuleFace.cpp
    src/widgets/ModulePlace.cpp
    src/widgets/ModulePowerSwitch.cpp
    src/widgets/ModuleShelf.cpp
    src/widgets/ModuleSoundButton.cpp
    src/widgets/AssemblyDice.cpp
    src/widgets/MaterialMenu.cpp
    src/widgets/ModuleTabs.cpp
    src/widgets/ModuleViews.cpp
    src/widgets/InstrumentName.cpp
    src/widgets/NavRail.cpp
    src/widgets/SideTip.cpp
    src/widgets/NoteGridPicker.cpp
    src/widgets/NumberDrag.cpp
    src/widgets/NoteTools.cpp
    src/widgets/OverviewPage.cpp
    src/widgets/ParamControl.cpp
    src/widgets/ParamKnob.cpp
    src/widgets/ParamMenu.cpp
    src/widgets/FeelOrnament.cpp
    src/widgets/ParamSwitch.cpp
    src/widgets/ParamValue.cpp
    src/widgets/SceneSelector.cpp
    src/widgets/SlotRow.cpp
    src/widgets/SlotMenu.cpp
    src/widgets/PatternKeys.cpp
    src/widgets/PatternTools.cpp
    src/widgets/KeyChoice.cpp
    src/widgets/DrawMenu.cpp
    src/widgets/RandomNotes.cpp
    src/widgets/PhraseSheet.cpp
    src/widgets/PhraseBoard.cpp
    src/widgets/PlayerButton.cpp
    src/widgets/PhraseRoll.cpp
    src/widgets/PhraseCurve.cpp
    src/widgets/PhraseCurveHead.cpp
    src/widgets/PhraseKeys.cpp
    src/widgets/QuantizePanel.cpp
    src/widgets/QuantizePill.cpp
    src/widgets/ValueKnob.cpp
    src/widgets/PhraseEditor.cpp
    src/widgets/RollCard.cpp
    src/widgets/LanePhrase.cpp
    src/widgets/TrackKnobs.cpp
    src/widgets/RollPicker.cpp
    src/widgets/RollChoice.cpp
    src/widgets/StringsRoll.cpp
    src/style/RollSketch.cpp
    src/widgets/PhrasePainter.cpp
    src/widgets/PresetBar.cpp
    src/widgets/RoomCard.cpp
    src/widgets/RoomKeyView.cpp
    src/widgets/RoomKeyLayoutLine.cpp
    src/widgets/RoomKeyLayoutMenu.cpp
    src/widgets/RoomKeySettings.cpp
    src/widgets/RoomPlan.cpp
    src/widgets/RoomZoom.cpp
    src/widgets/RowList.cpp
    src/widgets/Segments.cpp
    src/widgets/SequencerDock.cpp
    src/widgets/SwitchRow.cpp
    src/widgets/RoomPage.cpp
    src/widgets/StepCurveLanes.cpp
    src/widgets/StepHand.cpp
    src/widgets/StepPen.cpp
    src/widgets/StepEditor.cpp
    src/widgets/LoopDial.cpp
    src/widgets/LaneLoop.cpp
    src/widgets/LaneDrone.cpp
    src/widgets/ParamIcon.cpp
    src/widgets/ChoiceColumn.cpp
    src/widgets/VoicingColumn.cpp
    src/widgets/BreathColumn.cpp
    src/widgets/SoundBrowser.cpp
    src/widgets/SongStart.cpp
    src/widgets/visit/Visit.cpp
    src/widgets/visit/VisitCard.cpp
    src/widgets/visit/VisitScenes.cpp
    src/widgets/SympathyGraph.cpp
    src/widgets/TemplateShelf.cpp
    src/widgets/TrackLane.cpp
    src/widgets/TrackGlance.cpp
    src/widgets/TrackLine.cpp
    src/widgets/TrackStack.cpp
    src/widgets/FoldButton.cpp
    src/widgets/TrackSwitches.cpp
    src/widgets/TransportBar.cpp
    src/widgets/LibraryMenu.cpp
    src/widgets/ResponseView.cpp
    src/widgets/TuningColumn.cpp
    src/widgets/TuningMenu.cpp
    src/widgets/TuningScale.cpp
    src/widgets/WaveView.cpp
    src/widgets/pages/BodyPage.cpp
    src/widgets/pages/ChikariPage.cpp
    src/widgets/pages/DrumPage.cpp
    src/widgets/pages/KeysPage.cpp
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
    src/style/bodies/BarDrawing.cpp
    src/style/bodies/BellDrawing.cpp
    src/style/bodies/InstrumentDrawing.cpp
    src/style/bodies/InstrumentPlan.cpp
    src/style/bodies/Strand.cpp
    src/style/bodies/TableVeins.cpp
    src/style/bodies/MembraneDrawing.cpp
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

if(GRM_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
