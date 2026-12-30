# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier

juce_add_console_app(GrmMonolithTests
    PRODUCT_NAME "GrmMonolithTests"
)

target_sources(GrmMonolithTests PRIVATE
    ${GRM_CORE_SOURCES}
    main.cpp
    TestRunner.cpp
    cases/AppFoldersTest.cpp
    cases/BesselTest.cpp
    cases/FaderMoveTest.cpp
    cases/ModalKernelsTest.cpp
    cases/ChoiceIconTest.cpp
    cases/ArtistVoiceTest.cpp
    cases/ReleaseVersionTest.cpp
    cases/SnareUnitTest.cpp
    cases/DidjeridooTest.cpp
    cases/HostTailTest.cpp
    cases/LightTest.cpp
    cases/StringLightTest.cpp
    cases/LevelCalibrationTest.cpp
    cases/MultiOutputTest.cpp
    cases/OpenCardsTest.cpp
    cases/OpenTracksTest.cpp
    cases/PlacesTest.cpp
    cases/KickImpactTest.cpp
    cases/ShakerTest.cpp
    cases/ControlEffectTest.cpp
    cases/KnobTurnTest.cpp
    cases/ModuleControlsTest.cpp
    ${PROJECT_SOURCE_DIR}/src/services/ReleaseVersion.cpp
    cases/ExciterTest.cpp
    cases/GoldenRenderTest.cpp
    cases/MembraneBassTest.cpp
    cases/OutputStageTest.cpp
    cases/PanLfoTest.cpp
    cases/RoomKeyTest.cpp
    cases/LiveKnobTest.cpp
    cases/LoadTraceTest.cpp
    cases/RoomLoadTest.cpp
    cases/LiveLfoTest.cpp
    cases/GestureRoutesTest.cpp
    cases/PresetLibraryTest.cpp
    cases/PresetSwitchTest.cpp
    cases/RealtimeAllocationTest.cpp
    cases/RoomColorationTest.cpp
    cases/RoomMaterialsTest.cpp
    cases/DirectPathTest.cpp
    cases/EarlyReflectionsTest.cpp
    cases/RoomDesignCacheTest.cpp
    cases/RoomLinearityTest.cpp
    cases/RoomEchoDensityTest.cpp
    cases/RoomDirectToReverberantTest.cpp
    cases/RoomReverbTimeTest.cpp
    cases/GraphicEqualizerTest.cpp
    cases/RoomStereoBalanceTest.cpp
    cases/SceneTest.cpp
    cases/PatternTest.cpp
    cases/MelodyDrawTest.cpp
    cases/PhraseTest.cpp
    cases/TrackChordsTest.cpp
    cases/QuantizeTest.cpp
    cases/RollsTest.cpp
    cases/StepCurveTest.cpp
    cases/DrumTest.cpp
    cases/JingleTest.cpp
    cases/GuzhengTest.cpp
    cases/SarodTest.cpp
    cases/FluteTest.cpp
    cases/PresetRoomTest.cpp
    cases/ModulePowerTest.cpp
    cases/MixerChannelsTest.cpp
    cases/MetronomeTest.cpp
    cases/KeyRangeTest.cpp
    cases/WheelTest.cpp
    cases/NoteLookTest.cpp
    cases/MidiRoutesTest.cpp
    cases/RoomSwitchTest.cpp
    cases/TemperamentTest.cpp
    cases/TuningProfilesTest.cpp
    cases/TouchTest.cpp
    cases/NoteDelayTest.cpp
    cases/SceneSoundTest.cpp
    cases/PatternInstrumentsTest.cpp
    cases/SessionStateTest.cpp
    cases/StepSchedulerTest.cpp
    cases/SympathyTest.cpp
    cases/TopologyTest.cpp
    cases/NoteMapTest.cpp
    cases/PianoBenchmarkTest.cpp
    cases/PianoIdentificationTest.cpp
    cases/PianoWiresTest.cpp
    cases/LiveChangeTest.cpp
    cases/LiveDiceTest.cpp
    cases/PianoLoadTest.cpp
    cases/StringSetTest.cpp
    cases/StringBodyTest.cpp
    cases/StringSustainTest.cpp
    cases/StringBridgeTest.cpp
    cases/TarabTest.cpp
    cases/ChikariTest.cpp
    cases/MeendTest.cpp
    cases/VocalTest.cpp
    cases/PersistentStringsTest.cpp
    cases/ExtremeSettingsTest.cpp
    cases/MeterScaleTest.cpp
    cases/FeelEarTest.cpp
    cases/FeelEnergyTest.cpp
    cases/GrooveTest.cpp
    cases/LiveEntryTest.cpp
    cases/HandTimingTest.cpp
    cases/HandRollsTest.cpp
    cases/FeelMirrorTest.cpp
    cases/LiveStrokesTest.cpp
    cases/PlayersTest.cpp
    cases/FeelFlowerTest.cpp
    cases/SafetyNetTest.cpp
    cases/SlideTest.cpp
    cases/VoiceAllocationTest.cpp
    cases/AnsweringTest.cpp
    cases/VoiceBudgetTest.cpp
    cases/SolverRobustnessTest.cpp
    cases/SolverThreadTest.cpp
    cases/TripleBufferStressTest.cpp
    support/ToneSet.cpp
    support/AllocationTracker.cpp
    support/BandEnergy.cpp
    support/ExactSpectrum.cpp
    support/FineString.cpp
    support/IconFiles.cpp
    support/OctaveProfile.cpp
    support/DryMixRenderer.cpp
    support/RoomComparison.cpp
    support/FakeParameterSource.cpp
    support/GoldenStore.cpp
    support/LegacySession.cpp
    support/LightRig.cpp
    support/LevelStatistics.cpp
    support/ListeningCopy.cpp
    support/OfflineRenderer.cpp
    support/PitchDetector.cpp
    support/PhraseStage.cpp
    support/PresetSound.cpp
    support/ChangeJudge.cpp
    support/ChangeScenes.cpp
    support/RenderCommand.cpp
    support/RoomFinishOverrides.cpp
    support/ScenarioCatalog.cpp
    support/SolvedRoom.cpp
    support/TestBodies.cpp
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
    juce::juce_core
    juce::juce_audio_basics
    juce::juce_audio_formats
    juce::juce_recommended_config_flags
    cppgrm
)

grm_widen()

add_test(NAME golden_render COMMAND GrmMonolithTests)

# Explicit integration targets use the real editor controls without opening an audio device.
# A console program that opens the real editor.
function(grm_add_editor_program target source)
    add_executable(${target} EXCLUDE_FROM_ALL ${source})
    target_link_libraries(${target} PRIVATE GrmMonolith)
    target_include_directories(${target} PRIVATE $<TARGET_PROPERTY:GrmMonolith,INCLUDE_DIRECTORIES>)
    target_compile_definitions(${target} PRIVATE $<TARGET_PROPERTY:GrmMonolith,COMPILE_DEFINITIONS>)
endfunction()

function(grm_add_editor_test name)
    grm_add_editor_program(Grm${name}Tests ${name}Tests.cpp)
endfunction()

grm_add_editor_program(GrmScreenshot Screenshot.cpp)

grm_add_editor_test(PresetClose)
grm_add_editor_test(Demo)
grm_add_editor_test(LfoUi)
grm_add_editor_test(RoomKeyUi)
grm_add_editor_test(EditHistory)
grm_add_editor_test(LipsUi)
grm_add_editor_test(SceneTiming)
grm_add_editor_test(StringBridgeUi)
grm_add_editor_test(VoiceUi)
grm_add_editor_test(DisplayUi)
grm_add_editor_test(PhraseUi)
grm_add_editor_test(FeelUi)
grm_add_editor_test(StepCurveUi)
grm_add_editor_test(PatternUi)
grm_add_editor_test(LiveUi)
grm_add_editor_test(RollUi)
grm_add_editor_test(DiceUi)
grm_add_editor_test(DiceFeelUi)
grm_add_editor_test(PlayersUi)
grm_add_editor_test(GrooveUi)
grm_add_editor_test(HitsUi)
grm_add_editor_test(IntroUi)
grm_add_editor_test(MirrorUi)
grm_add_editor_test(ProjectUi)
grm_add_editor_test(ResponseUi)
grm_add_editor_test(DrumUi)
grm_add_editor_test(PadUi)
grm_add_editor_test(PadsUi)
grm_add_editor_test(RecordUi)
grm_add_editor_test(ShellUi)
grm_add_editor_test(ReachUi)
grm_add_editor_test(BodyUi)
grm_add_editor_test(MixerUi)
grm_add_editor_test(CardModesUi)
grm_add_editor_test(SelectionUi)
grm_add_editor_test(FoldUi)
grm_add_editor_test(PatternSoundUi)
grm_add_editor_test(PianoUi)
target_sources(GrmPianoUiTests PRIVATE support/OfflineRenderer.cpp)
target_include_directories(GrmPianoUiTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
grm_add_editor_test(FrameCostUi)
grm_add_editor_test(BrushUi)
grm_add_editor_test(TuningUi)
grm_add_editor_test(ModuleSoundUi)
grm_add_editor_test(NameUi)
grm_add_editor_test(RestUi)
grm_add_editor_test(SequencerUi)
grm_add_editor_test(HomeUi)
grm_add_editor_test(LinkUi)
grm_add_link(GrmLinkUiTests)
grm_add_editor_test(VisitUi)
grm_add_editor_test(KeysUi)
grm_add_editor_test(PagesUi)
grm_add_editor_test(PreviewUi)
grm_add_editor_test(BodyPlayUi)
grm_add_editor_test(ViewsUi)
grm_add_editor_test(AssemblyUi)
grm_add_editor_test(HandsUi)
grm_add_editor_test(ChangeUi)
target_sources(GrmAssemblyUiTests PRIVATE support/OfflineRenderer.cpp support/PitchDetector.cpp)
target_include_directories(GrmAssemblyUiTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
