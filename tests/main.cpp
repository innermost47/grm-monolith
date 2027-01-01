// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include <cstring>
#include <memory>
#include "TestRunner.h"
#include "cases/projects/AppFoldersTest.h"
#include "cases/bodies/BesselTest.h"
#include "cases/changes/FaderMoveTest.h"
#include "cases/bodies/ModalKernelsTest.h"
#include "cases/projects/ChoiceIconTest.h"
#include "cases/projects/ArtistVoiceTest.h"
#include "cases/projects/FoldersTest.h"
#include "cases/projects/ReleaseVersionTest.h"
#include "cases/drums/SnareUnitTest.h"
#include "cases/winds/DidjeridooTest.h"
#include "cases/engine/HostTailTest.h"
#include "cases/engine/LightTest.h"
#include "cases/strings/StringLightTest.h"
#include "cases/mix/LevelCalibrationTest.h"
#include "cases/mix/MultiOutputTest.h"
#include "cases/modules/OpenCardsTest.h"
#include "cases/sequencer/OpenTracksTest.h"
#include "cases/modules/PlacesTest.h"
#include "cases/drums/KickImpactTest.h"
#include "cases/drums/ShakerTest.h"
#include "cases/changes/ControlEffectTest.h"
#include "cases/changes/KnobTurnTest.h"
#include "cases/modules/ModuleControlsTest.h"
#include "cases/bodies/ExciterTest.h"
#include "cases/changes/GoldenRenderTest.h"
#include "cases/drums/MembraneBassTest.h"
#include "cases/mix/OutputStageTest.h"
#include "cases/recording/TakeFilesTest.h"
#include "cases/recording/TakeEditTest.h"
#include "cases/recording/TakeExportTest.h"
#include "cases/gestures/PanLfoTest.h"
#include "cases/room/RoomKeyTest.h"
#include "cases/changes/LiveKnobTest.h"
#include "cases/engine/LoadTraceTest.h"
#include "cases/room/RoomLoadTest.h"
#include "cases/gestures/GestureRoutesTest.h"
#include "cases/changes/LiveLfoTest.h"
#include "cases/projects/PresetLibraryTest.h"
#include "cases/changes/PresetSwitchTest.h"
#include "cases/engine/RealtimeAllocationTest.h"
#include "cases/room/RoomColorationTest.h"
#include "cases/room/RoomMaterialsTest.h"
#include "cases/room/DirectPathTest.h"
#include "cases/room/EarlyReflectionsTest.h"
#include "cases/room/RoomDesignCacheTest.h"
#include "cases/room/RoomLinearityTest.h"
#include "cases/room/RoomEchoDensityTest.h"
#include "cases/room/RoomDirectToReverberantTest.h"
#include "cases/room/RoomReverbTimeTest.h"
#include "cases/room/GraphicEqualizerTest.h"
#include "cases/room/RoomStereoBalanceTest.h"
#include "cases/projects/SessionStateTest.h"
#include "cases/sequencer/StepSchedulerTest.h"
#include "cases/bodies/NoteMapTest.h"
#include "cases/piano/PianoBenchmarkTest.h"
#include "cases/piano/PianoIdentificationTest.h"
#include "cases/piano/PianoWiresTest.h"
#include "cases/changes/LiveChangeTest.h"
#include "cases/changes/LiveDiceTest.h"
#include "cases/piano/PianoLoadTest.h"
#include "cases/strings/StringSetTest.h"
#include "cases/strings/StringBodyTest.h"
#include "cases/strings/StringSustainTest.h"
#include "cases/strings/StringBridgeTest.h"
#include "cases/strings/TarabTest.h"
#include "cases/strings/ChikariTest.h"
#include "cases/strings/MeendTest.h"
#include "cases/winds/VocalTest.h"
#include "cases/strings/PersistentStringsTest.h"
#include "cases/bodies/ExtremeSettingsTest.h"
#include "cases/mix/MeterScaleTest.h"
#include "cases/feel/FeelEarTest.h"
#include "cases/feel/FeelEnergyTest.h"
#include "cases/feel/GrooveTest.h"
#include "cases/feel/LiveEntryTest.h"
#include "cases/feel/FeelMirrorTest.h"
#include "cases/feel/FeelExchangeTest.h"
#include "cases/feel/HandTimingTest.h"
#include "cases/rolls/HandRollsTest.h"
#include "cases/feel/LiveStrokesTest.h"
#include "cases/modules/PlayersTest.h"
#include "cases/feel/FeelFlowerTest.h"
#include "cases/changes/SafetyNetTest.h"
#include "cases/scenes/SceneTest.h"
#include "cases/sequencer/PatternTest.h"
#include "cases/dice/MelodyDrawTest.h"
#include "cases/drums/DrumTest.h"
#include "cases/drums/JingleTest.h"
#include "cases/strings/GuzhengTest.h"
#include "cases/strings/SarodTest.h"
#include "cases/winds/BreathPlayTest.h"
#include "cases/winds/BreathStagesTest.h"
#include "cases/winds/AirForecastTest.h"
#include "cases/winds/FluteFingersTest.h"
#include "cases/rolls/BreathCurveTest.h"
#include "cases/winds/BreathingTest.h"
#include "cases/winds/KeyBreathTest.h"
#include "cases/winds/FingerSlideTest.h"
#include "cases/winds/LipWheelsTest.h"
#include "cases/winds/FluteAttackTest.h"
#include "cases/winds/HarmonicFluteTest.h"
#include "cases/winds/FluteTest.h"
#include "cases/winds/ReedInstrumentsTest.h"
#include "cases/winds/SungNotesTest.h"
#include "cases/winds/VoiceBodyTest.h"
#include "cases/winds/VoiceAttackTest.h"
#include "cases/winds/voice/AirTubeTest.h"
#include "cases/winds/voice/TractLengthTest.h"
#include "cases/winds/voice/MouthKeysTest.h"
#include "cases/winds/voice/MouthTakeTest.h"
#include "cases/winds/voice/SongDiceTest.h"
#include "cases/winds/voice/SungWordsTest.h"
#include "cases/winds/voice/SpeechMannerTest.h"
#include "cases/winds/voice/VoiceFleshTest.h"
#include "cases/winds/voice/SpellingTest.h"
#include "cases/winds/voice/BolTest.h"
#include "cases/winds/voice/VoiceForwardTest.h"
#include "cases/winds/voice/VoiceLineTest.h"
#include "cases/winds/voice/WordKeysTest.h"
#include "cases/winds/voice/ClearWordsTest.h"
#include "cases/winds/voice/SaidWordsTest.h"
#include "cases/winds/voice/ThroatTest.h"
#include "cases/winds/VoicePushTest.h"
#include "cases/drones/DronePresetsTest.h"
#include "cases/drones/DroneTest.h"
#include "cases/winds/ReedBrightnessTest.h"
#include "cases/winds/WindLeapTest.h"
#include "cases/room/PresetRoomTest.h"
#include "cases/sequencer/MetronomeTest.h"
#include "cases/mix/MixerChannelsTest.h"
#include "cases/modules/ModulePowerTest.h"
#include "cases/midi/HesitationTest.h"
#include "cases/midi/KeyRangeTest.h"
#include "cases/midi/WheelTest.h"
#include "cases/sequencer/NoteLookTest.h"
#include "cases/midi/MidiRoutesTest.h"
#include "cases/room/RoomSwitchTest.h"
#include "cases/tuning/TemperamentTest.h"
#include "cases/tuning/TuningProfilesTest.h"
#include "cases/midi/TouchTest.h"
#include "cases/midi/NoteDelayTest.h"
#include "cases/rolls/PhraseTest.h"
#include "cases/feel/TrackChordsTest.h"
#include "cases/sequencer/QuantizeTest.h"
#include "cases/rolls/RollsTest.h"
#include "cases/rolls/SequencerOffTest.h"
#include "cases/sequencer/StepCurveTest.h"
#include "cases/scenes/SceneSoundTest.h"
#include "cases/sequencer/PatternInstrumentsTest.h"
#include "cases/strings/SlideTest.h"
#include "cases/bodies/SympathyTest.h"
#include "cases/bodies/TopologyTest.h"
#include "cases/engine/VoiceAllocationTest.h"
#include "cases/strings/AnsweringTest.h"
#include "cases/engine/VoiceBudgetTest.h"
#include "cases/bodies/SolverRobustnessTest.h"
#include "cases/engine/SolverThreadTest.h"
#include "cases/engine/TripleBufferStressTest.h"
#include "support/render/RenderCommand.h"
#include "support/reference/TestPart.h"

namespace
{
	bool hasFlag(int argc, char **argv, const char *flag)
	{
		for (int i = 1; i < argc; ++i)
			if (std::strcmp(argv[i], flag) == 0)
				return true;
		return false;
	}

	// The value following `flag`, or an empty string.
	const char *flagValue(int argc, char **argv, const char *flag)
	{
		for (int i = 1; i + 1 < argc; ++i)
			if (std::strcmp(argv[i], flag) == 0)
				return argv[i + 1];
		return "";
	}
}

int main(int argc, char **argv)
{
	using namespace grmtest;

	if (const auto *preset = flagValue(argc, argv, "--render"); *preset)
		return RenderCommand::run(preset, flagValue(argc, argv, "--out"), flagValue(argc, argv, "--seconds"),
			flagValue(argc, argv, "--set"), flagValue(argc, argv, "--events")) ? 0 : 1;

	const bool record = hasFlag(argc, argv, "--record");
	// the golden references are local (not tracked by git): a fresh clone, such as the CI, has none to compare with
	const bool skipGolden = hasFlag(argc, argv, "--skip-golden");
	// Compare against an isolated build without touching the local reference library.
	const char *comparison = flagValue(argc, argv, "--compare-golden");

	TestRunner runner;
	// --only Name1,Name2: run just these test cases
	runner.select(flagValue(argc, argv, "--only"));
	// --about m1_size, --hands 4, --thorough: see TestPart
	TestPart::current().thorough = std::find(argv, argv + argc, std::string("--thorough")) != argv + argc;
	TestPart::current().about = flagValue(argc, argv, "--about");
	if (const std::string hands = flagValue(argc, argv, "--hands"); !hands.empty())
		TestPart::current().hands = std::stoi(hands);
	// --part 2/4: of the long ones, only this share of their cases
	if (const std::string part = flagValue(argc, argv, "--part"); !part.empty() && !TestPart::current().read(part))
		return 1;
	if (!skipGolden)
		runner.add(std::make_unique<GoldenRenderTest>(
			GoldenStore(!record && *comparison ? comparison : GRM_GOLDEN_DIR),
			record ? GoldenRenderTest::Mode::Record : GoldenRenderTest::Mode::Compare));

	if (!record)
	{
		runner.add(std::make_unique<TripleBufferStressTest>());
		runner.add(std::make_unique<SolverRobustnessTest>());
		runner.add(std::make_unique<SolverThreadTest>());
		runner.add(std::make_unique<RealtimeAllocationTest>());
		runner.add(std::make_unique<PanLfoTest>());
		runner.add(std::make_unique<RoomKeyTest>());
		runner.add(std::make_unique<LiveLfoTest>());
		runner.add(std::make_unique<GestureRoutesTest>());
		runner.add(std::make_unique<LiveKnobTest>());
		runner.add(std::make_unique<LoadTraceTest>());
		runner.add(std::make_unique<RoomLoadTest>());
		runner.add(std::make_unique<RoomStereoBalanceTest>());
		runner.add(std::make_unique<RoomColorationTest>());
		runner.add(std::make_unique<RoomMaterialsTest>());
		runner.add(std::make_unique<DirectPathTest>());
		runner.add(std::make_unique<EarlyReflectionsTest>());
		runner.add(std::make_unique<RoomDesignCacheTest>());
		runner.add(std::make_unique<RoomLinearityTest>());
		runner.add(std::make_unique<RoomEchoDensityTest>());
		runner.add(std::make_unique<RoomDirectToReverberantTest>());
		runner.add(std::make_unique<GraphicEqualizerTest>());
		runner.add(std::make_unique<RoomReverbTimeTest>());
		runner.add(std::make_unique<StepSchedulerTest>());
		runner.add(std::make_unique<SessionStateTest>());
		runner.add(std::make_unique<MembraneBassTest>());
		runner.add(std::make_unique<TopologyTest>());
		runner.add(std::make_unique<NoteMapTest>());
		runner.add(std::make_unique<PersistentStringsTest>());
		runner.add(std::make_unique<PianoIdentificationTest>());
		runner.add(std::make_unique<PianoWiresTest>());
		runner.add(std::make_unique<LiveChangeTest>());
		runner.add(std::make_unique<LiveDiceTest>());
		runner.add(std::make_unique<PianoLoadTest>());
		runner.add(std::make_unique<StringSetTest>());
		runner.add(std::make_unique<StringBodyTest>());
		runner.add(std::make_unique<StringSustainTest>());
		runner.add(std::make_unique<StringBridgeTest>());
		runner.add(std::make_unique<TarabTest>());
		runner.add(std::make_unique<ChikariTest>());
		runner.add(std::make_unique<MeendTest>(flagValue(argc, argv, "--meend-wav")));
		runner.add(std::make_unique<VocalTest>());
		runner.add(std::make_unique<PianoBenchmarkTest>(hasFlag(argc, argv, "--piano-full"),
													  flagValue(argc, argv, "--piano-midi"), flagValue(argc, argv, "--piano-wav"),
													  hasFlag(argc, argv, "--piano-closed"), hasFlag(argc, argv, "--piano-board"),
													  flagValue(argc, argv, "--string-profile")));
		runner.add(std::make_unique<ExtremeSettingsTest>());
		runner.add(std::make_unique<MeterScaleTest>());
		runner.add(std::make_unique<FeelEarTest>());
		runner.add(std::make_unique<FeelEnergyTest>());
		runner.add(std::make_unique<GrooveTest>());
		runner.add(std::make_unique<LiveStrokesTest>());
		runner.add(std::make_unique<LiveEntryTest>());
		runner.add(std::make_unique<HandTimingTest>());
		runner.add(std::make_unique<HandRollsTest>());
		runner.add(std::make_unique<FeelMirrorTest>());
		runner.add(std::make_unique<FeelExchangeTest>());
		runner.add(std::make_unique<PlayersTest>());
		runner.add(std::make_unique<FeelFlowerTest>());
		runner.add(std::make_unique<SafetyNetTest>());
		runner.add(std::make_unique<SlideTest>());
		runner.add(std::make_unique<SceneTest>());
		runner.add(std::make_unique<PatternTest>());
		runner.add(std::make_unique<MelodyDrawTest>());
		runner.add(std::make_unique<PhraseTest>());
		runner.add(std::make_unique<TrackChordsTest>());
		runner.add(std::make_unique<QuantizeTest>());
		runner.add(std::make_unique<RollsTest>());
		runner.add(std::make_unique<StepCurveTest>());
		runner.add(std::make_unique<DrumTest>());
		runner.add(std::make_unique<JingleTest>());
		runner.add(std::make_unique<GuzhengTest>());
		runner.add(std::make_unique<SarodTest>());
		runner.add(std::make_unique<FluteTest>());
		runner.add(std::make_unique<ReedInstrumentsTest>());
		runner.add(std::make_unique<ReedBrightnessTest>());
		runner.add(std::make_unique<DronePresetsTest>());
		runner.add(std::make_unique<DroneTest>());
		runner.add(std::make_unique<WindLeapTest>());
		runner.add(std::make_unique<FluteAttackTest>());
		runner.add(std::make_unique<HarmonicFluteTest>());
		runner.add(std::make_unique<BreathPlayTest>());
		runner.add(std::make_unique<BreathStagesTest>());
		runner.add(std::make_unique<AirForecastTest>());
		runner.add(std::make_unique<FluteFingersTest>());
		runner.add(std::make_unique<SungNotesTest>());
		runner.add(std::make_unique<VoiceBodyTest>());
		runner.add(std::make_unique<VoiceAttackTest>());
		runner.add(std::make_unique<AirTubeTest>());
		runner.add(std::make_unique<TractLengthTest>());
		runner.add(std::make_unique<SaidWordsTest>());
		runner.add(std::make_unique<ClearWordsTest>());
		runner.add(std::make_unique<MouthKeysTest>());
		runner.add(std::make_unique<MouthTakeTest>());
		runner.add(std::make_unique<SungWordsTest>());
		runner.add(std::make_unique<SpeechMannerTest>());
		runner.add(std::make_unique<VoiceFleshTest>());
		runner.add(std::make_unique<SpellingTest>());
		runner.add(std::make_unique<BolTest>());
		runner.add(std::make_unique<VoiceForwardTest>());
		runner.add(std::make_unique<VoiceLineTest>());
		runner.add(std::make_unique<WordKeysTest>());
		runner.add(std::make_unique<SongDiceTest>());
		runner.add(std::make_unique<ThroatTest>());
		runner.add(std::make_unique<VoicePushTest>());
		runner.add(std::make_unique<BreathCurveTest>());
		runner.add(std::make_unique<SequencerOffTest>());
		runner.add(std::make_unique<BreathingTest>());
		runner.add(std::make_unique<KeyBreathTest>());
		runner.add(std::make_unique<FingerSlideTest>());
		runner.add(std::make_unique<LipWheelsTest>());
		runner.add(std::make_unique<PresetRoomTest>());
		runner.add(std::make_unique<ModulePowerTest>());
		runner.add(std::make_unique<MixerChannelsTest>());
		runner.add(std::make_unique<MetronomeTest>());
		runner.add(std::make_unique<HesitationTest>());
		runner.add(std::make_unique<KeyRangeTest>());
		runner.add(std::make_unique<WheelTest>());
		runner.add(std::make_unique<NoteLookTest>());
		runner.add(std::make_unique<MidiRoutesTest>());
		runner.add(std::make_unique<RoomSwitchTest>());
		runner.add(std::make_unique<TemperamentTest>());
		runner.add(std::make_unique<TuningProfilesTest>());
		runner.add(std::make_unique<TouchTest>());
		runner.add(std::make_unique<NoteDelayTest>());
		runner.add(std::make_unique<SceneSoundTest>());
		runner.add(std::make_unique<PatternInstrumentsTest>());
		runner.add(std::make_unique<SympathyTest>());
		runner.add(std::make_unique<ExciterTest>());
		runner.add(std::make_unique<OutputStageTest>());
		runner.add(std::make_unique<TakeFilesTest>());
		runner.add(std::make_unique<TakeEditTest>());
		runner.add(std::make_unique<TakeExportTest>());
		runner.add(std::make_unique<VoiceAllocationTest>());
		runner.add(std::make_unique<AnsweringTest>());
		runner.add(std::make_unique<VoiceBudgetTest>());
		runner.add(std::make_unique<PresetLibraryTest>());
		runner.add(std::make_unique<PresetSwitchTest>());
		runner.add(std::make_unique<ChoiceIconTest>());
		runner.add(std::make_unique<ArtistVoiceTest>());
		runner.add(std::make_unique<FoldersTest>());
		runner.add(std::make_unique<AppFoldersTest>());
		runner.add(std::make_unique<BesselTest>());
		runner.add(std::make_unique<FaderMoveTest>());
		runner.add(std::make_unique<ModalKernelsTest>());
		runner.add(std::make_unique<ReleaseVersionTest>());
		runner.add(std::make_unique<SnareUnitTest>());
		runner.add(std::make_unique<DidjeridooTest>());
		runner.add(std::make_unique<HostTailTest>());
		runner.add(std::make_unique<LightTest>());
		runner.add(std::make_unique<StringLightTest>());
		runner.add(std::make_unique<LevelCalibrationTest>());
		runner.add(std::make_unique<MultiOutputTest>());
		runner.add(std::make_unique<OpenCardsTest>());
		runner.add(std::make_unique<OpenTracksTest>());
		runner.add(std::make_unique<PlacesTest>());
		runner.add(std::make_unique<KickImpactTest>());
		runner.add(std::make_unique<ShakerTest>());
		runner.add(std::make_unique<ModuleControlsTest>());
		runner.add(std::make_unique<ControlEffectTest>());
		runner.add(std::make_unique<KnobTurnTest>());
	}

	return runner.runAll() ? 0 : 1;
}
