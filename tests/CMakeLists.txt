# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier

juce_add_console_app(GrmMonolithTests
    PRODUCT_NAME "GrmMonolithTests"
)

target_sources(GrmMonolithTests PRIVATE
    ${GRM_CORE_SOURCES}
    main.cpp
    TestRunner.cpp
    cases/projects/AppFoldersTest.cpp
    cases/bodies/BesselTest.cpp
    cases/changes/FaderMoveTest.cpp
    cases/bodies/ModalKernelsTest.cpp
    cases/projects/ChoiceIconTest.cpp
    cases/projects/ArtistVoiceTest.cpp
    cases/projects/FoldersTest.cpp
    cases/projects/ReleaseVersionTest.cpp
    cases/drones/DronePresetsTest.cpp
    cases/drones/DroneTest.cpp
    cases/drums/SnareUnitTest.cpp
    cases/winds/DidjeridooTest.cpp
    cases/engine/HostTailTest.cpp
    cases/engine/LightTest.cpp
    cases/strings/StringLightTest.cpp
    cases/mix/LevelCalibrationTest.cpp
    cases/mix/MultiOutputTest.cpp
    cases/modules/OpenCardsTest.cpp
    cases/sequencer/OpenTracksTest.cpp
    cases/modules/PlacesTest.cpp
    cases/drums/KickImpactTest.cpp
    cases/drums/ShakerTest.cpp
    cases/changes/ControlEffectTest.cpp
    cases/changes/KnobTurnTest.cpp
    cases/modules/ModuleControlsTest.cpp
    ${PROJECT_SOURCE_DIR}/src/services/ReleaseVersion.cpp
    cases/bodies/ExciterTest.cpp
    cases/changes/GoldenRenderTest.cpp
    cases/drums/MembraneBassTest.cpp
    cases/mix/OutputStageTest.cpp
    cases/recording/TakeFilesTest.cpp
    cases/recording/TakeEditTest.cpp
    cases/recording/TakeExportTest.cpp
    cases/gestures/PanLfoTest.cpp
    cases/room/RoomKeyTest.cpp
    cases/changes/LiveKnobTest.cpp
    cases/engine/LoadTraceTest.cpp
    cases/room/RoomLoadTest.cpp
    cases/changes/LiveLfoTest.cpp
    cases/gestures/GestureRoutesTest.cpp
    cases/projects/PresetLibraryTest.cpp
    cases/changes/PresetSwitchTest.cpp
    cases/engine/RealtimeAllocationTest.cpp
    cases/room/RoomColorationTest.cpp
    cases/room/RoomMaterialsTest.cpp
    cases/room/DirectPathTest.cpp
    cases/room/EarlyReflectionsTest.cpp
    cases/room/RoomDesignCacheTest.cpp
    cases/room/RoomLinearityTest.cpp
    cases/room/RoomEchoDensityTest.cpp
    cases/room/RoomDirectToReverberantTest.cpp
    cases/room/RoomReverbTimeTest.cpp
    cases/room/GraphicEqualizerTest.cpp
    cases/room/RoomStereoBalanceTest.cpp
    cases/scenes/SceneTest.cpp
    cases/sequencer/PatternTest.cpp
    cases/dice/MelodyDrawTest.cpp
    cases/rolls/PhraseTest.cpp
    cases/feel/TrackChordsTest.cpp
    cases/sequencer/QuantizeTest.cpp
    cases/rolls/RollsTest.cpp
    cases/rolls/SequencerOffTest.cpp
    cases/sequencer/StepCurveTest.cpp
    cases/drums/DrumTest.cpp
    cases/drums/JingleTest.cpp
    cases/strings/GuzhengTest.cpp
    cases/strings/SarodTest.cpp
    cases/winds/BreathPlayTest.cpp
    cases/winds/BreathStagesTest.cpp
    cases/winds/AirForecastTest.cpp
    cases/winds/FluteFingersTest.cpp
    cases/rolls/BreathCurveTest.cpp
    cases/winds/BreathingTest.cpp
    cases/winds/FingerSlideTest.cpp
    cases/winds/LipWheelsTest.cpp
    cases/winds/FluteAttackTest.cpp
    cases/winds/HarmonicFluteTest.cpp
    cases/winds/FluteTest.cpp
    cases/winds/ReedInstrumentsTest.cpp
    cases/winds/SungNotesTest.cpp
    cases/winds/VoiceBodyTest.cpp
    cases/winds/VoiceAttackTest.cpp
    cases/winds/voice/AirTubeTest.cpp
    cases/winds/voice/TractLengthTest.cpp
    cases/winds/voice/MouthKeysTest.cpp
    cases/winds/voice/MouthTakeTest.cpp
    cases/winds/voice/SongDiceTest.cpp
    cases/winds/voice/SungWordsTest.cpp
    cases/winds/voice/SpeechMannerTest.cpp
    cases/winds/voice/VoiceFleshTest.cpp
    cases/winds/voice/SpellingTest.cpp
    cases/winds/voice/BolTest.cpp
    cases/winds/voice/VoiceForwardTest.cpp
    cases/winds/voice/VoiceLineTest.cpp
    cases/winds/voice/WordKeysTest.cpp
    cases/winds/voice/SaidWordsTest.cpp
    cases/winds/voice/ClearWordsTest.cpp
    cases/winds/voice/ThroatTest.cpp
    cases/winds/VoicePushTest.cpp
    cases/winds/KeyBreathTest.cpp
    cases/winds/ReedBrightnessTest.cpp
    cases/winds/WindLeapTest.cpp
    cases/room/PresetRoomTest.cpp
    cases/modules/ModulePowerTest.cpp
    cases/mix/MixerChannelsTest.cpp
    cases/sequencer/MetronomeTest.cpp
    cases/midi/HesitationTest.cpp
    cases/midi/KeyRangeTest.cpp
    cases/midi/WheelTest.cpp
    cases/sequencer/NoteLookTest.cpp
    cases/midi/MidiRoutesTest.cpp
    cases/room/RoomSwitchTest.cpp
    cases/tuning/TemperamentTest.cpp
    cases/tuning/TuningProfilesTest.cpp
    cases/midi/TouchTest.cpp
    cases/midi/NoteDelayTest.cpp
    cases/scenes/SceneSoundTest.cpp
    cases/sequencer/PatternInstrumentsTest.cpp
    cases/projects/SessionStateTest.cpp
    cases/sequencer/StepSchedulerTest.cpp
    cases/bodies/SympathyTest.cpp
    cases/bodies/TopologyTest.cpp
    cases/bodies/NoteMapTest.cpp
    cases/piano/PianoBenchmarkTest.cpp
    cases/piano/PianoIdentificationTest.cpp
    cases/piano/PianoWiresTest.cpp
    cases/changes/LiveChangeTest.cpp
    cases/changes/LiveDiceTest.cpp
    cases/piano/PianoLoadTest.cpp
    cases/strings/StringSetTest.cpp
    cases/strings/StringBodyTest.cpp
    cases/strings/StringSustainTest.cpp
    cases/strings/StringBridgeTest.cpp
    cases/strings/TarabTest.cpp
    cases/strings/ChikariTest.cpp
    cases/strings/MeendTest.cpp
    cases/winds/VocalTest.cpp
    cases/strings/PersistentStringsTest.cpp
    cases/bodies/ExtremeSettingsTest.cpp
    cases/mix/MeterScaleTest.cpp
    cases/feel/FeelEarTest.cpp
    cases/feel/FeelEnergyTest.cpp
    cases/feel/GrooveTest.cpp
    cases/feel/LiveEntryTest.cpp
    cases/feel/HandTimingTest.cpp
    cases/rolls/HandRollsTest.cpp
    cases/feel/FeelMirrorTest.cpp
    cases/feel/FeelExchangeTest.cpp
    cases/feel/LiveStrokesTest.cpp
    cases/modules/PlayersTest.cpp
    cases/feel/FeelFlowerTest.cpp
    cases/changes/SafetyNetTest.cpp
    cases/strings/SlideTest.cpp
    cases/engine/VoiceAllocationTest.cpp
    cases/strings/AnsweringTest.cpp
    cases/engine/VoiceBudgetTest.cpp
    cases/bodies/SolverRobustnessTest.cpp
    cases/engine/SolverThreadTest.cpp
    cases/engine/TripleBufferStressTest.cpp
    support/measure/ToneSet.cpp
    support/measure/AllocationTracker.cpp
    support/measure/BandEnergy.cpp
    support/measure/ExactSpectrum.cpp
    support/reference/FineString.cpp
    support/stage/IconFiles.cpp
    support/measure/OctaveProfile.cpp
    support/render/DryMixRenderer.cpp
    support/measure/RoomComparison.cpp
    support/stage/FakeParameterSource.cpp
    support/render/GoldenStore.cpp
    support/stage/Flutist.cpp
    support/stage/ReedPlayer.cpp
    support/stage/HeldNote.cpp
    support/stage/LegacySession.cpp
    support/stage/LightRig.cpp
    support/measure/LevelStatistics.cpp
    support/render/ListeningCopy.cpp
    support/render/OfflineRenderer.cpp
    support/measure/PitchDetector.cpp
    support/stage/PhraseStage.cpp
    support/render/PresetSound.cpp
    support/measure/ChangeJudge.cpp
    support/stage/ChangeScenes.cpp
    support/render/RenderCommand.cpp
    support/reference/RoomFinishOverrides.cpp
    support/stage/ScenarioCatalog.cpp
    support/reference/SolvedRoom.cpp
    support/reference/TestBodies.cpp
)

target_include_directories(GrmMonolithTests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${PROJECT_SOURCE_DIR}/src"
)

target_compile_definitions(GrmMonolithTests PRIVATE
    JUCE_USE_CURL=0
    JUCE_WEB_BROWSER=0
    JUCE_STANDALONE_APPLICATION=1
    GRM_GOLDEN_DIR="${CMAKE_CURRENT_SOURCE_DIR}/golden"
    GRM_PRESETS_DIR="${PROJECT_SOURCE_DIR}/assets/presets"
    GRM_SOURCE_DIR="${PROJECT_SOURCE_DIR}/src"
    GRM_DEMOS_DIR="${PROJECT_SOURCE_DIR}/assets/demos"
    GRM_ICONS_DIR="${PROJECT_SOURCE_DIR}/assets/icons"
)

target_link_libraries(GrmMonolithTests PRIVATE
    grm_lame
    juce::juce_core
    juce::juce_audio_basics
    juce::juce_audio_formats
    juce::juce_recommended_config_flags
    cppgrm
)

grm_widen()

# As for the plugin, but for the tests alone: here the engine is compiled as it is, so that what it forgets to include is seen.
if(GRM_PRECOMPILE)
    target_precompile_headers(GrmMonolithTests PRIVATE $<$<COMPILE_LANGUAGE:CXX>:<juce_audio_formats/juce_audio_formats.h$<ANGLE-R>>)
    file(GLOB GRM_JUCE_SOURCES "${JUCE_SOURCE_DIR}/modules/*/*.cpp")
    set_source_files_properties(${GRM_JUCE_SOURCES} ${GRM_CORE_SOURCES} PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
endif()

add_test(NAME golden_render COMMAND GrmMonolithTests)

# Explicit integration targets use the real editor controls without opening an audio device.
# A console program that opens the real editor.
function(grm_add_editor_program target source)
    add_executable(${target} EXCLUDE_FROM_ALL ${source} support/stage/OwnDesktop.cpp)
    target_link_libraries(${target} PRIVATE GrmMonolith)
    target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}" $<TARGET_PROPERTY:GrmMonolith,INCLUDE_DIRECTORIES>)
    target_compile_definitions(${target} PRIVATE $<TARGET_PROPERTY:GrmMonolith,COMPILE_DEFINITIONS>)
endfunction()

# path: under tests/ui, without its Tests.cpp.
function(grm_add_editor_test path)
    get_filename_component(name ${path} NAME)
    grm_add_editor_program(Grm${name}Tests ui/${path}Tests.cpp)
endfunction()

grm_add_editor_program(GrmScreenshot ui/shell/Screenshot.cpp)

grm_add_editor_test(projects/PresetClose)
grm_add_editor_test(projects/Demo)
grm_add_editor_test(gestures/LfoUi)
grm_add_editor_test(keys/RoomKeyUi)
grm_add_editor_test(sequencer/EditHistory)
grm_add_editor_test(bodies/LipsUi)
grm_add_editor_test(sequencer/SceneTiming)
grm_add_editor_test(bodies/StringBridgeUi)
grm_add_editor_test(bodies/VoiceUi)
grm_add_editor_test(bodies/SungMouthUi)
grm_add_editor_test(shell/DisplayUi)
grm_add_editor_test(sequencer/PhraseUi)
grm_add_editor_test(feel/FeelUi)
grm_add_editor_test(gestures/StepCurveUi)
grm_add_editor_test(sequencer/PatternUi)
grm_add_editor_test(feel/LiveUi)
grm_add_editor_test(sequencer/RollUi)
grm_add_editor_test(sequencer/RollFitUi)
grm_add_editor_test(sequencer/FluteRollUi)
grm_add_editor_test(sequencer/VoiceRollUi)
grm_add_editor_test(sequencer/SongPageUi)
grm_add_editor_test(sequencer/OneTrackUi)
grm_add_editor_test(sequencer/MouthTakeUi)
grm_add_editor_test(sequencer/AnimateUi)
grm_add_editor_test(dice/DiceUi)
grm_add_editor_test(dice/DiceFeelUi)
grm_add_editor_test(feel/PlayersUi)
grm_add_editor_test(feel/GrooveUi)
grm_add_editor_test(feel/HitsUi)
grm_add_editor_test(shell/IntroUi)
grm_add_editor_test(feel/MirrorUi)
grm_add_editor_test(feel/SoloUi)
grm_add_editor_test(feel/HeedUi)
grm_add_editor_test(projects/ProjectUi)
grm_add_editor_test(bodies/ResponseUi)
grm_add_editor_test(bodies/DrumUi)
grm_add_editor_test(keys/DroneUi)
grm_add_editor_test(keys/PadUi)
grm_add_editor_test(keys/PadsUi)
grm_add_editor_test(mapping/MappingUi)
grm_add_editor_test(mapping/PadLightsUi)
grm_add_editor_test(keys/MidiLinksUi)
target_sources(GrmMidiLinksUiTests PRIVATE support/measure/AllocationTracker.cpp)
grm_add_editor_test(sequencer/RecordUi)
grm_add_editor_test(shell/ShellUi)
grm_add_editor_test(feel/ReachUi)
grm_add_editor_test(bodies/BodyUi)
grm_add_editor_test(mix/MixerUi)
grm_add_editor_test(recording/MasterUi)
grm_add_editor_test(recording/FilmUi)
grm_add_editor_test(recording/TakeUi)
grm_add_editor_test(recording/ExportUi)
grm_add_editor_test(modules/CardModesUi)
grm_add_editor_test(sequencer/SelectionUi)
grm_add_editor_test(shell/FoldUi)
grm_add_editor_test(sequencer/PatternSoundUi)
grm_add_editor_test(bodies/PianoUi)
target_sources(GrmPianoUiTests PRIVATE support/render/OfflineRenderer.cpp)
grm_add_editor_test(shell/FrameCostUi)
grm_add_editor_test(shell/BrushUi)
grm_add_editor_test(keys/TuningUi)
grm_add_editor_test(keys/TuneAllUi)
grm_add_editor_test(shell/TipsUi)
grm_add_editor_test(sequencer/SceneKeysUi)
grm_add_editor_test(projects/PresetPlaceUi)
grm_add_editor_test(modules/ModuleSoundUi)
grm_add_editor_test(shell/NameUi)
grm_add_editor_test(shell/RestUi)
grm_add_editor_test(sequencer/SequencerUi)
grm_add_editor_test(shell/HomeUi)
grm_add_editor_test(sequencer/LinkUi)
grm_add_link(GrmLinkUiTests)
grm_add_editor_test(shell/VisitUi)
grm_add_editor_test(keys/KeysUi)
grm_add_editor_test(keys/ComputerKeysUi)
grm_add_editor_test(keys/MouthUi)
grm_add_editor_test(shell/PagesUi)
grm_add_editor_test(sequencer/PreviewUi)
grm_add_editor_test(bodies/BodyPlayUi)
grm_add_editor_test(winds/BlowUi)
grm_add_editor_test(shell/ViewsUi)
grm_add_editor_test(bodies/AssemblyUi)
grm_add_editor_test(keys/HandsUi)
grm_add_editor_test(modules/ChangeUi)
target_sources(GrmAssemblyUiTests PRIVATE support/render/OfflineRenderer.cpp support/measure/PitchDetector.cpp)
