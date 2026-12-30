// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include <cstring>
#include <memory>
#include "TestRunner.h"
#include "cases/AppFoldersTest.h"
#include "cases/BesselTest.h"
#include "cases/FaderMoveTest.h"
#include "cases/ModalKernelsTest.h"
#include "cases/ChoiceIconTest.h"
#include "cases/ArtistVoiceTest.h"
#include "cases/ReleaseVersionTest.h"
#include "cases/SnareUnitTest.h"
#include "cases/DidjeridooTest.h"
#include "cases/HostTailTest.h"
#include "cases/LightTest.h"
#include "cases/StringLightTest.h"
#include "cases/LevelCalibrationTest.h"
#include "cases/MultiOutputTest.h"
#include "cases/OpenCardsTest.h"
#include "cases/OpenTracksTest.h"
#include "cases/PlacesTest.h"
#include "cases/KickImpactTest.h"
#include "cases/ShakerTest.h"
#include "cases/ControlEffectTest.h"
#include "cases/KnobTurnTest.h"
#include "cases/ModuleControlsTest.h"
#include "cases/ExciterTest.h"
#include "cases/GoldenRenderTest.h"
#include "cases/MembraneBassTest.h"
#include "cases/OutputStageTest.h"
#include "cases/PanLfoTest.h"
#include "cases/RoomKeyTest.h"
#include "cases/LiveKnobTest.h"
#include "cases/LoadTraceTest.h"
#include "cases/RoomLoadTest.h"
#include "cases/GestureRoutesTest.h"
#include "cases/LiveLfoTest.h"
#include "cases/PresetLibraryTest.h"
#include "cases/PresetSwitchTest.h"
#include "cases/RealtimeAllocationTest.h"
#include "cases/RoomColorationTest.h"
#include "cases/RoomMaterialsTest.h"
#include "cases/DirectPathTest.h"
#include "cases/EarlyReflectionsTest.h"
#include "cases/RoomDesignCacheTest.h"
#include "cases/RoomLinearityTest.h"
#include "cases/RoomEchoDensityTest.h"
#include "cases/RoomDirectToReverberantTest.h"
#include "cases/RoomReverbTimeTest.h"
#include "cases/GraphicEqualizerTest.h"
#include "cases/RoomStereoBalanceTest.h"
#include "cases/SessionStateTest.h"
#include "cases/StepSchedulerTest.h"
#include "cases/NoteMapTest.h"
#include "cases/PianoBenchmarkTest.h"
#include "cases/PianoIdentificationTest.h"
#include "cases/PianoWiresTest.h"
#include "cases/LiveChangeTest.h"
#include "cases/LiveDiceTest.h"
#include "cases/PianoLoadTest.h"
#include "cases/StringSetTest.h"
#include "cases/StringBodyTest.h"
#include "cases/StringSustainTest.h"
#include "cases/StringBridgeTest.h"
#include "cases/TarabTest.h"
#include "cases/ChikariTest.h"
#include "cases/MeendTest.h"
#include "cases/VocalTest.h"
#include "cases/PersistentStringsTest.h"
#include "cases/ExtremeSettingsTest.h"
#include "cases/MeterScaleTest.h"
#include "cases/FeelEarTest.h"
#include "cases/FeelEnergyTest.h"
#include "cases/GrooveTest.h"
#include "cases/LiveEntryTest.h"
#include "cases/FeelMirrorTest.h"
#include "cases/HandTimingTest.h"
#include "cases/HandRollsTest.h"
#include "cases/LiveStrokesTest.h"
#include "cases/PlayersTest.h"
#include "cases/FeelFlowerTest.h"
#include "cases/SafetyNetTest.h"
#include "cases/SceneTest.h"
#include "cases/PatternTest.h"
#include "cases/MelodyDrawTest.h"
#include "cases/DrumTest.h"
#include "cases/JingleTest.h"
#include "cases/GuzhengTest.h"
#include "cases/SarodTest.h"
#include "cases/FluteTest.h"
#include "cases/PresetRoomTest.h"
#include "cases/MetronomeTest.h"
#include "cases/MixerChannelsTest.h"
#include "cases/ModulePowerTest.h"
#include "cases/KeyRangeTest.h"
#include "cases/WheelTest.h"
#include "cases/NoteLookTest.h"
#include "cases/MidiRoutesTest.h"
#include "cases/RoomSwitchTest.h"
#include "cases/TemperamentTest.h"
#include "cases/TuningProfilesTest.h"
#include "cases/TouchTest.h"
#include "cases/NoteDelayTest.h"
#include "cases/PhraseTest.h"
#include "cases/TrackChordsTest.h"
#include "cases/QuantizeTest.h"
#include "cases/RollsTest.h"
#include "cases/StepCurveTest.h"
#include "cases/SceneSoundTest.h"
#include "cases/PatternInstrumentsTest.h"
#include "cases/SlideTest.h"
#include "cases/SympathyTest.h"
#include "cases/TopologyTest.h"
#include "cases/VoiceAllocationTest.h"
#include "cases/AnsweringTest.h"
#include "cases/VoiceBudgetTest.h"
#include "cases/SolverRobustnessTest.h"
#include "cases/SolverThreadTest.h"
#include "cases/TripleBufferStressTest.h"
#include "support/RenderCommand.h"
#include "support/TestPart.h"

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
		runner.add(std::make_unique<PresetRoomTest>());
		runner.add(std::make_unique<ModulePowerTest>());
		runner.add(std::make_unique<MixerChannelsTest>());
		runner.add(std::make_unique<MetronomeTest>());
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
		runner.add(std::make_unique<VoiceAllocationTest>());
		runner.add(std::make_unique<AnsweringTest>());
		runner.add(std::make_unique<VoiceBudgetTest>());
		runner.add(std::make_unique<PresetLibraryTest>());
		runner.add(std::make_unique<PresetSwitchTest>());
		runner.add(std::make_unique<ChoiceIconTest>());
		runner.add(std::make_unique<ArtistVoiceTest>());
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
