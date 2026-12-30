// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/scenes/SceneSoundTest.h"
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
#include <juce_audio_basics/juce_audio_basics.h>
#include "core/engine/CoreConstants.hpp"
#include "core/engine/Engine.h"
#include "core/drums/Drums.h"
#include "core/modules/InstrumentNames.h"
#include "core/gestures/KnobRests.h"
#include "core/modules/ModuleInstrument.h"
#include "core/bodies/NetworkSolver.h"
#include "core/modules/ParameterRegistry.h"
#include "core/scenes/SceneBank.h"
#include "core/scenes/SceneSoundSolver.h"
#include "core/scenes/SceneSoundSwitch.h"
#include "core/scenes/SceneSoundSync.h"
#include "core/room/RoomDesignCache.h"
#include "core/sequencer/SequencerPlayer.h"
#include "core/engine/TripleBuffer.hpp"
#include "core/tuning/Tuning.h"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "models/scenes/SceneModel.hpp"
#include "models/sequencer/SequencerData.h"
#include "support/stage/FakeParameterSource.h"
#include "support/measure/PitchDetector.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		constexpr int NOTE = 60;
		constexpr float OCTAVE_UP = 12.0f;
		constexpr int SCENE_A = 0, SCENE_B = 3, UNTOUCHED = 9;
		constexpr double LISTEN_FROM_SECONDS = 0.15, LISTEN_SECONDS = 0.2;
		// The string's stiffness sharpens its upper octave by some tens of cents: the check only tells an octave (1200)
		// from a unison (0).
		constexpr double MAX_PITCH_ERROR_CENTS = 100.0;

		bool check(bool ok, const char *what)
		{
			std::printf("    [%s] %s\n", ok ? "ok" : "FAIL", what);
			return ok;
		}

		std::size_t indexOf(const std::string &id)
		{
			const auto &defs = ParameterRegistry::definitions();
			for (std::size_t i = 0; i < defs.size(); ++i)
				if (defs[i].id == id)
					return i;
			return defs.size();
		}

		// Module 1 a plucked string tuned `pitch` semitones away, the other modules silent.
		Settings stringSettings(float pitch)
		{
			auto settings = ParameterRegistry::defaults();
			settings.values["m1_geom"] = static_cast<float>(GEOM_STRING);
			settings.values["m1_exciter"] = static_cast<float>(ExciterPluck);
			settings.values["m1_pitch"] = pitch;
			for (int m = 1; m < NUM_MODULES; ++m)
				settings.values[ParameterRegistry::modulePrefix(m) + "geom"] = static_cast<float>(GEOM_OFF);
			return settings;
		}

		SceneSound stringSound(float pitch, const char *preset)
		{
			const auto settings = stringSettings(pitch);
			SceneSound sound{{}, preset};
			for (const auto &def : ParameterRegistry::definitions())
				sound.values.push_back(settings[def.id]);
			return sound;
		}

		void gateFirstStep(SequencerData &data, int scene)
		{
			auto &step = data.steps({scene, 0})[0];
			step.gate.store(true);
			step.note.store(NOTE);
		}

		bool soundsAreKept()
		{
			auto data = std::make_unique<SequencerData>();
			const auto a = stringSound(0.0f, "A"), b = stringSound(OCTAVE_UP, "B");
			bool ok = check(!data->sounds.has(SCENE_A) && data->sounds.version(SCENE_A) == 0, "a new scene has no sound");
			gateFirstStep(*data, SCENE_A);
			data->sounds.set(SCENE_A, a);
			const auto first = data->sounds.version(SCENE_A);
			data->sounds.set(SCENE_A, a);
			ok &= check(first != 0 && data->sounds.version(SCENE_A) == first, "the same sound again keeps its version");
			data->sounds.set(SCENE_A, b);
			ok &= check(data->sounds.version(SCENE_A) != first && data->sounds.get(SCENE_A)->preset == "B",
						"a new sound gives the scene a new version");
			data->sounds.set(SCENE_A, a);

			const int target = SceneBank::clone(*data, SCENE_A);
			ok &= check(target >= 0 && data->sounds.get(target)->values == a.values, "a clone takes the scene's sound");
			SceneBank::paste(*data, UNTOUCHED, SceneBank::copy(*data, UNTOUCHED + 1));
			ok &= check(!data->sounds.has(UNTOUCHED), "pasting a scene without a sound leaves none");

			auto copy = std::make_unique<SequencerData>();
			copy->fromXml(*data->toXml());
			const auto read = copy->sounds.get(SCENE_A);
			ok &= check(read && read->values == a.values && read->preset == "A" && copy->sounds.has(target) &&
							!copy->sounds.has(UNTOUCHED),
						"the sounds are saved with the session and read back");

			auto older = data->toXml();
			auto *param = older->getChildByName("PATTERN")->getChildByName("SOUND")->getChildByAttribute(APVTS_PARAM_ID, "m1_pitch");
			older->getChildByName("PATTERN")->getChildByName("SOUND")->removeChildElement(param, true);
			copy->fromXml(*older);
			const auto &defs = ParameterRegistry::definitions();
			ok &= check(copy->sounds.get(SCENE_A)->values[indexOf("m1_pitch")] == defs[indexOf("m1_pitch")].defaultValue,
						"a parameter missing from a saved sound (added since) takes its default");

			data->resetScene(SCENE_A);
			ok &= check(!data->sounds.has(SCENE_A), "clearing a scene clears its sound");
			return ok;
		}

		// The parameters (a fake), the preset shown, and the sync between them and the active scene.
		struct Live
		{
			std::unique_ptr<SequencerData> data = std::make_unique<SequencerData>();
			FakeParameterSource parameters;
			InstrumentNames names;
			juce::String preset = "A";
			bool dirty = false;
			std::unique_ptr<SceneSoundSync> sync;

			Live()
			{
				SceneSoundSync::Live live;
				live.parameters = &parameters;
				live.write = [this](const SceneSound &sound)
				{
					const auto &defs = ParameterRegistry::definitions();
					for (std::size_t i = 0; i < defs.size(); ++i)
						if (!defs[i].session)
							parameters.set(defs[i].id, sound.values[i]);
					names.set(sound.names);
				};
				live.names = [this]
				{ return names.all(); };
				live.rests = []
				{ return KnobRests().all(); };
				live.presetName = [this]
				{ return preset; };
				live.presetDirty = [this]
				{ return dirty; };
				live.showPreset = [this](const juce::String &name, bool edited)
				{
					preset = name;
					dirty = edited;
				};
				sync = std::make_unique<SceneSoundSync>(*data, std::move(live));
			}
			float tension() const { return parameters.valueAt(indexOf("m1_tension")); }
			float storedTension(int scene) const { return data->sounds.get(scene)->values[indexOf("m1_tension")]; }
		};

		bool sessionKeepsLiveEdits()
		{
			Live live;
			live.sync->update(SCENE_A);
			live.data->sounds.set(SCENE_B, stringSound(0.0f, "Old"));
			live.data->editedScene.store(SCENE_B);
			live.parameters.set("m1_tension", 152.0f);
			live.sync->restoreSession(juce::String("Keys"), true);
			live.sync->update(SCENE_B);
			bool ok = check(live.preset == "Keys" && live.dirty && live.tension() == 152.0f &&
							live.storedTension(SCENE_B) == live.tension() && !live.data->sounds.has(SCENE_A),
							"session edits win over the older scene snapshot on the first timer tick");

			Live restored;
			restored.data->fromXml(*live.data->toXml());
			restored.sync->restoreSession(std::nullopt, false);
			ok &= check(restored.preset == "Keys" && restored.dirty, "an older session can recover the scene's preset");
			const auto edited = *restored.data->sounds.get(SCENE_B);
			restored.data->sounds.set(SCENE_A, edited);
			auto saved = edited;
			saved.dirty = false;
			restored.data->sounds.replacePreset(saved);
			ok &= check(!restored.data->sounds.get(SCENE_A)->dirty && !restored.data->sounds.get(SCENE_B)->dirty,
						"saving clears the edit mark on every linked scene");
			restored.sync->restoreSession(juce::String(), false);
			ok &= check(restored.preset.isEmpty() && !restored.dirty, "an unnamed session stays unnamed");
			return ok;
		}

		bool namesGoWithTheSound()
		{
			// What the instrument is, from one version to the next: its parameter and its choice.
			auto strings = stringSettings(0.0f);
			strings.values["m1_keytrack"] = 1.0f;
			strings.values["m1_string_set"] = 2.0f;
			const auto idOf = [](const Settings &settings) { return juce::String(ModuleInstrument::id([&settings](const std::string &suffix) { return settings["m1_" + suffix]; })); };
			const auto sitar = idOf(strings);
			strings.values["m1_string_set"] = 3.0f;
			bool ok = check(sitar == "string_set:2" && idOf(strings) != sitar, "an instrument is known by its parameter and its choice");

			Live live;
			auto &data = *live.data;
			gateFirstStep(data, SCENE_A);
			gateFirstStep(data, SCENE_B);
			live.sync->update(SCENE_A);
			live.names.give(0, {"  Grand sitar ", sitar});
			ok &= check(live.names.given(0, sitar) == "Grand sitar" && live.names.given(0, idOf(strings)).isEmpty() && live.names.given(1, sitar).isEmpty(),
						"a name is that of one instrument of one module");
			const auto version = data.sounds.version(SCENE_A);
			live.sync->update(SCENE_A);
			ok &= check(data.sounds.get(SCENE_A)->names[0].instrument.name == "Grand sitar" && data.sounds.version(SCENE_A) == version, "it goes into the scene's sound, which is not solved again");

			live.sync->update(SCENE_B);
			live.preset = "Other";
			live.names.set({});
			live.sync->update(SCENE_B);
			live.sync->update(SCENE_A);
			ok &= check(live.names.given(0, sitar) == "Grand sitar", "back on its scene, it is there again");
			live.sync->update(SCENE_B);
			ok &= check(live.names.given(0, sitar).isEmpty(), "the other scene has none");

			auto copy = std::make_unique<SequencerData>();
			copy->fromXml(*data.toXml());
			ok &= check(copy->sounds.get(SCENE_A)->names == data.sounds.get(SCENE_A)->names && copy->sounds.get(SCENE_B)->names == GivenNames{}, "the session keeps it");

			auto named = data.sounds.get(SCENE_A)->names;
			named[1].pads[5] = {"Dhun", Drums::strokeId(DrumTabla, {}, 5)};
			juce::XmlElement sound("PARAMS");
			InstrumentNames::write(sound, named);
			const auto read = InstrumentNames::take(sound);
			ok &= check(read == named && sound.getNumAttributes() == 0, "a saved sound gives it back, and keeps only its parameters");

			live.names.give(0, {juce::String::repeatedString("m", 90), sitar});
			ok &= check(live.names.given(0, sitar).length() == InstrumentNames::LONGEST, "no name is too long for the window");
			DrumPads pads;
			live.names.givePad(0, 5, {"Dhun", Drums::strokeId(DrumTabla, pads, 5)});
			pads[5].stroke = 3;
			ok &= check(live.names.givenPad(0, 5, Drums::strokeId(DrumTabla, {}, 5)) == "Dhun" && live.names.givenPad(0, 5, Drums::strokeId(DrumTabla, pads, 5)).isEmpty() &&
							live.names.givenPad(0, 5, Drums::strokeId(DrumBayan, {}, 5)).isEmpty(),
						"a stroke has its name while its pad plays it");
			live.names.givePad(0, 5, {});
			live.names.give(0, {" ", sitar});
			ok &= check(live.names.all() == GivenNames{}, "an empty name is none");
			return ok;
		}

		bool activeSceneOwnsTheSound()
		{
			Live live;
			auto &data = *live.data;
			for (int p = 0; p < 4; ++p)
				gateFirstStep(data, p);

			live.parameters.set("m1_tension", 100.0f);
			for (int p = 0; p < 3; ++p)
				live.sync->update(p); // scenes 1 to 3 made under preset A
			live.sync->update(3);
			live.preset = "B"; // then preset B loaded on scene 4
			live.parameters.set("m1_tension", 200.0f);
			live.sync->update(3);
			bool ok = check(live.storedTension(0) == 100.0f && live.storedTension(2) == 100.0f &&
								data.sounds.get(2)->preset == "A" && live.storedTension(3) == 200.0f &&
								data.sounds.get(3)->preset == "B",
							"scenes 1-3 keep preset A's sound, scene 4 preset B's");

			const auto generation = data.soundGeneration.load();
			live.sync->update(1);
			ok &= check(live.tension() == 100.0f && live.preset == "A" && data.soundGeneration.load() > generation,
						"back on scene 2, the parameters and the preset shown are its own");

			live.parameters.set("m1_tension", 150.0f);
			live.sync->update(1);
			live.sync->update(3);
			ok &= check(live.storedTension(1) == 150.0f && live.tension() == 200.0f,
						"a knob turned on a scene stays with it when another one plays");

			live.sync->update(UNTOUCHED);
			ok &= check(live.tension() == 200.0f && !data.sounds.has(UNTOUCHED),
						"an untouched scene keeps the sound playing and takes none");
			return ok;
		}

		// An engine, the scenes' sounds solved ahead and the player, as the processor wires them.
		struct Stage
		{
			std::unique_ptr<Engine> engine = std::make_unique<Engine>();
			std::unique_ptr<SequencerData> data = std::make_unique<SequencerData>();
			std::unique_ptr<TripleBuffer<SceneModel>> solved = std::make_unique<TripleBuffer<SceneModel>>();
			std::unique_ptr<SceneSoundSwitch> soundSwitch = std::make_unique<SceneSoundSwitch>(*data, *solved);
			std::unique_ptr<SceneSoundSolver> solver = std::make_unique<SceneSoundSolver>(*data, *solved);
			std::unique_ptr<RoomDesignCache> roomCache = std::make_unique<RoomDesignCache>();
			PatternCue cue{*data};
			SequencerPlayer player{cue};

			explicit Stage(bool sceneHasSound)
			{
				engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
				auto current = std::make_unique<Model>();
				NetworkSolver::solve(stringSettings(0.0f), DEFAULT_SAMPLE_RATE, *current);
				engine->updateModel(*current);
				player.attachSounds(soundSwitch.get());
				gateFirstStep(*data, SCENE_B);
				if (sceneHasSound)
					data->sounds.set(SCENE_B, stringSound(OCTAVE_UP, "B"));
			}
			void pressKey() { player.sceneKey(SEQ_SCENE_KEY_FIRST + SCENE_B, true, *engine); }
			void solve() { solver->update(DEFAULT_SAMPLE_RATE, roomCache.get()); }
			void barLine()
			{
				soundSwitch->beginBlock(*engine, true);
				player.playStep(*data, *engine, {}, true);
			}
			// The pitch of the first note, heard once its attack is over.
			double heardPitch(double expected)
			{
				juce::AudioBuffer<float> block(2, RENDER_BLOCK_SIZE);
				std::vector<double> left;
				const int blocks = static_cast<int>((LISTEN_FROM_SECONDS + LISTEN_SECONDS) * DEFAULT_SAMPLE_RATE) / RENDER_BLOCK_SIZE;
				const int skipped = static_cast<int>(LISTEN_FROM_SECONDS * DEFAULT_SAMPLE_RATE) / RENDER_BLOCK_SIZE;
				for (int b = 0; b < blocks; ++b)
				{
					block.clear();
					engine->render(block);
					if (b >= skipped)
						for (int i = 0; i < RENDER_BLOCK_SIZE; ++i)
							left.push_back(block.getSample(0, i));
				}
				return PitchDetector::detect(left, DEFAULT_SAMPLE_RATE, expected);
			}
		};

		double cents(double heard, double expected) { return 1200.0 * std::log2(heard / expected); }

		bool soundSwitchesAtTheBar()
		{
			Stage own(true);
			own.pressKey();
			own.solve();
			own.barLine();
			const double played = Tuning::noteFrequency(NOTE);
			const double switched = own.heardPitch(played * 2.0);

			Stage none(false);
			none.pressKey();
			none.solve();
			none.barLine();
			const double kept = none.heardPitch(played);

			// The two first notes compared with each other: the same string, its own sound an octave up.
			std::printf("    first note: %.1f Hz with its own sound (an octave up), %.1f Hz without one (%+.0f cents apart)\n",
						switched, kept, cents(switched, kept));
			bool ok = check(std::abs(cents(switched, kept) - 1200.0) < MAX_PITCH_ERROR_CENTS && own.data->soundScene.load() == SCENE_B,
							"a scene starting at its bar line plays its first note with its own sound");
			ok &= check(none.data->soundScene.load() == SCENE_B && !none.data->sounds.has(SCENE_B),
						"a scene without a sound plays on with the current one");

			Stage late(true);
			late.pressKey();
			late.barLine(); // the key came too late: nothing solved yet
			const bool startedOnTime = late.data->playingScene.load() == SCENE_B && late.data->soundScene.load() != SCENE_B;
			late.solve();
			late.soundSwitch->beginBlock(*late.engine, true);
			ok &= check(startedOnTime && late.data->soundScene.load() == SCENE_B,
						"a sound solved too late: the scene starts on time, its sound follows as soon as it is ready");

			const auto fromParameters = std::make_unique<Model>();
			NetworkSolver::solve(stringSettings(0.0f), DEFAULT_SAMPLE_RATE, *fromParameters);
			fromParameters->generation = own.data->soundGeneration.load();
			const bool stale = !own.soundSwitch->take(*fromParameters, *own.engine);
			own.data->soundGeneration.fetch_add(1); // SceneSoundSync wrote the scene's sound into the parameters
			fromParameters->generation = own.data->soundGeneration.load();
			ok &= check(stale && own.soundSwitch->take(*fromParameters, *own.engine),
						"a model solved from the parameters before they hold the new sound is refused, a newer one taken");
			return ok;
		}
	}

	bool SceneSoundTest::run()
	{
		bool ok = soundsAreKept();
		ok &= sessionKeepsLiveEdits();
		ok &= activeSceneOwnsTheSound();
		ok &= namesGoWithTheSound();
		ok &= soundSwitchesAtTheBar();
		return ok;
	}
}
