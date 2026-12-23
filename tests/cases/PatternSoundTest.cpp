// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/PatternSoundTest.h"
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
#include <juce_audio_basics/juce_audio_basics.h>
#include "core/CoreConstants.hpp"
#include "core/Engine.h"
#include "core/Drums.h"
#include "core/InstrumentNames.h"
#include "core/KnobRests.h"
#include "core/ModuleInstrument.h"
#include "core/NetworkSolver.h"
#include "core/ParameterRegistry.h"
#include "core/PatternBank.h"
#include "core/PatternSoundSolver.h"
#include "core/PatternSoundSwitch.h"
#include "core/PatternSoundSync.h"
#include "core/RoomDesignCache.h"
#include "core/SequencerPlayer.h"
#include "core/TripleBuffer.hpp"
#include "core/Tuning.h"
#include "models/ExciterType.hpp"
#include "models/ModuleGeom.hpp"
#include "models/PatternModel.hpp"
#include "models/SequencerData.h"
#include "support/FakeParameterSource.h"
#include "support/PitchDetector.h"
#include "support/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		constexpr int NOTE = 60;
		constexpr float OCTAVE_UP = 12.0f;
		constexpr int PATTERN_A = 0, PATTERN_B = 3, UNTOUCHED = 9;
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

		PatternSound stringSound(float pitch, const char *preset)
		{
			const auto settings = stringSettings(pitch);
			PatternSound sound{{}, preset};
			for (const auto &def : ParameterRegistry::definitions())
				sound.values.push_back(settings[def.id]);
			return sound;
		}

		void gateFirstStep(SequencerData &data, int pattern)
		{
			auto &step = data.steps(pattern, 0)[0];
			step.gate.store(true);
			step.note.store(NOTE);
		}

		bool soundsAreKept()
		{
			auto data = std::make_unique<SequencerData>();
			const auto a = stringSound(0.0f, "A"), b = stringSound(OCTAVE_UP, "B");
			bool ok = check(!data->sounds.has(PATTERN_A) && data->sounds.version(PATTERN_A) == 0, "a new pattern has no sound");
			gateFirstStep(*data, PATTERN_A);
			data->sounds.set(PATTERN_A, a);
			const auto first = data->sounds.version(PATTERN_A);
			data->sounds.set(PATTERN_A, a);
			ok &= check(first != 0 && data->sounds.version(PATTERN_A) == first, "the same sound again keeps its version");
			data->sounds.set(PATTERN_A, b);
			ok &= check(data->sounds.version(PATTERN_A) != first && data->sounds.get(PATTERN_A)->preset == "B",
						"a new sound gives the pattern a new version");
			data->sounds.set(PATTERN_A, a);

			const int target = PatternBank::clone(*data, PATTERN_A);
			ok &= check(target >= 0 && data->sounds.get(target)->values == a.values, "a clone takes the pattern's sound");
			PatternBank::paste(*data, UNTOUCHED, PatternBank::copy(*data, UNTOUCHED + 1));
			ok &= check(!data->sounds.has(UNTOUCHED), "pasting a pattern without a sound leaves none");

			auto copy = std::make_unique<SequencerData>();
			copy->fromXml(*data->toXml());
			const auto read = copy->sounds.get(PATTERN_A);
			ok &= check(read && read->values == a.values && read->preset == "A" && copy->sounds.has(target) &&
							!copy->sounds.has(UNTOUCHED),
						"the sounds are saved with the session and read back");

			auto older = data->toXml();
			auto *param = older->getChildByName("PATTERN")->getChildByName("SOUND")->getChildByAttribute(APVTS_PARAM_ID, "m1_pitch");
			older->getChildByName("PATTERN")->getChildByName("SOUND")->removeChildElement(param, true);
			copy->fromXml(*older);
			const auto &defs = ParameterRegistry::definitions();
			ok &= check(copy->sounds.get(PATTERN_A)->values[indexOf("m1_pitch")] == defs[indexOf("m1_pitch")].defaultValue,
						"a parameter missing from a saved sound (added since) takes its default");

			data->resetPattern(PATTERN_A);
			ok &= check(!data->sounds.has(PATTERN_A), "clearing a pattern clears its sound");
			return ok;
		}

		// The parameters (a fake), the preset shown, and the sync between them and the active pattern.
		struct Live
		{
			std::unique_ptr<SequencerData> data = std::make_unique<SequencerData>();
			FakeParameterSource parameters;
			InstrumentNames names;
			juce::String preset = "A";
			bool dirty = false;
			std::unique_ptr<PatternSoundSync> sync;

			Live()
			{
				PatternSoundSync::Live live;
				live.parameters = &parameters;
				live.write = [this](const PatternSound &sound)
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
				sync = std::make_unique<PatternSoundSync>(*data, std::move(live));
			}
			float tension() const { return parameters.valueAt(indexOf("m1_tension")); }
			float storedTension(int pattern) const { return data->sounds.get(pattern)->values[indexOf("m1_tension")]; }
		};

		bool sessionKeepsLiveEdits()
		{
			Live live;
			live.sync->update(PATTERN_A);
			live.data->sounds.set(PATTERN_B, stringSound(0.0f, "Old"));
			live.data->editedPattern.store(PATTERN_B);
			live.parameters.set("m1_tension", 152.0f);
			live.sync->restoreSession(juce::String("Keys"), true);
			live.sync->update(PATTERN_B);
			bool ok = check(live.preset == "Keys" && live.dirty && live.tension() == 152.0f &&
							live.storedTension(PATTERN_B) == live.tension() && !live.data->sounds.has(PATTERN_A),
							"session edits win over the older pattern snapshot on the first timer tick");

			Live restored;
			restored.data->fromXml(*live.data->toXml());
			restored.sync->restoreSession(std::nullopt, false);
			ok &= check(restored.preset == "Keys" && restored.dirty, "an older session can recover the pattern's preset");
			const auto edited = *restored.data->sounds.get(PATTERN_B);
			restored.data->sounds.set(PATTERN_A, edited);
			auto saved = edited;
			saved.dirty = false;
			restored.data->sounds.replacePreset(saved);
			ok &= check(!restored.data->sounds.get(PATTERN_A)->dirty && !restored.data->sounds.get(PATTERN_B)->dirty,
						"saving clears the edit mark on every linked pattern");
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
			gateFirstStep(data, PATTERN_A);
			gateFirstStep(data, PATTERN_B);
			live.sync->update(PATTERN_A);
			live.names.give(0, {"  Grand sitar ", sitar});
			ok &= check(live.names.given(0, sitar) == "Grand sitar" && live.names.given(0, idOf(strings)).isEmpty() && live.names.given(1, sitar).isEmpty(),
						"a name is that of one instrument of one module");
			const auto version = data.sounds.version(PATTERN_A);
			live.sync->update(PATTERN_A);
			ok &= check(data.sounds.get(PATTERN_A)->names[0].instrument.name == "Grand sitar" && data.sounds.version(PATTERN_A) == version, "it goes into the pattern's sound, which is not solved again");

			live.sync->update(PATTERN_B);
			live.preset = "Other";
			live.names.set({});
			live.sync->update(PATTERN_B);
			live.sync->update(PATTERN_A);
			ok &= check(live.names.given(0, sitar) == "Grand sitar", "back on its pattern, it is there again");
			live.sync->update(PATTERN_B);
			ok &= check(live.names.given(0, sitar).isEmpty(), "the other pattern has none");

			auto copy = std::make_unique<SequencerData>();
			copy->fromXml(*data.toXml());
			ok &= check(copy->sounds.get(PATTERN_A)->names == data.sounds.get(PATTERN_A)->names && copy->sounds.get(PATTERN_B)->names == GivenNames{}, "the session keeps it");

			auto named = data.sounds.get(PATTERN_A)->names;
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

		bool activePatternOwnsTheSound()
		{
			Live live;
			auto &data = *live.data;
			for (int p = 0; p < 4; ++p)
				gateFirstStep(data, p);

			live.parameters.set("m1_tension", 100.0f);
			for (int p = 0; p < 3; ++p)
				live.sync->update(p); // patterns 1 to 3 made under preset A
			live.sync->update(3);
			live.preset = "B"; // then preset B loaded on pattern 4
			live.parameters.set("m1_tension", 200.0f);
			live.sync->update(3);
			bool ok = check(live.storedTension(0) == 100.0f && live.storedTension(2) == 100.0f &&
								data.sounds.get(2)->preset == "A" && live.storedTension(3) == 200.0f &&
								data.sounds.get(3)->preset == "B",
							"patterns 1-3 keep preset A's sound, pattern 4 preset B's");

			const auto generation = data.soundGeneration.load();
			live.sync->update(1);
			ok &= check(live.tension() == 100.0f && live.preset == "A" && data.soundGeneration.load() > generation,
						"back on pattern 2, the parameters and the preset shown are its own");

			live.parameters.set("m1_tension", 150.0f);
			live.sync->update(1);
			live.sync->update(3);
			ok &= check(live.storedTension(1) == 150.0f && live.tension() == 200.0f,
						"a knob turned on a pattern stays with it when another one plays");

			live.sync->update(UNTOUCHED);
			ok &= check(live.tension() == 200.0f && !data.sounds.has(UNTOUCHED),
						"an untouched pattern keeps the sound playing and takes none");
			return ok;
		}

		// An engine, the patterns' sounds solved ahead and the player, as the processor wires them.
		struct Stage
		{
			std::unique_ptr<Engine> engine = std::make_unique<Engine>();
			std::unique_ptr<SequencerData> data = std::make_unique<SequencerData>();
			std::unique_ptr<TripleBuffer<PatternModel>> solved = std::make_unique<TripleBuffer<PatternModel>>();
			std::unique_ptr<PatternSoundSwitch> soundSwitch = std::make_unique<PatternSoundSwitch>(*data, *solved);
			std::unique_ptr<PatternSoundSolver> solver = std::make_unique<PatternSoundSolver>(*data, *solved);
			std::unique_ptr<RoomDesignCache> roomCache = std::make_unique<RoomDesignCache>();
			SequencerPlayer player;

			explicit Stage(bool patternHasSound)
			{
				engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
				auto current = std::make_unique<Model>();
				NetworkSolver::solve(stringSettings(0.0f), DEFAULT_SAMPLE_RATE, *current);
				engine->updateModel(*current);
				player.attachSounds(soundSwitch.get());
				gateFirstStep(*data, PATTERN_B);
				if (patternHasSound)
					data->sounds.set(PATTERN_B, stringSound(OCTAVE_UP, "B"));
			}
			void pressKey() { player.patternKey(SEQ_PATTERN_KEY_FIRST + PATTERN_B, true, *engine); }
			void solve() { solver->update(DEFAULT_SAMPLE_RATE, roomCache.get()); }
			void barLine()
			{
				soundSwitch->beginBlock(*engine);
				player.playStep(*data, *engine, 0, true);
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
			bool ok = check(std::abs(cents(switched, kept) - 1200.0) < MAX_PITCH_ERROR_CENTS && own.data->soundPattern.load() == PATTERN_B,
							"a pattern starting at its bar line plays its first note with its own sound");
			ok &= check(none.data->soundPattern.load() == PATTERN_B && !none.data->sounds.has(PATTERN_B),
						"a pattern without a sound plays on with the current one");

			Stage late(true);
			late.pressKey();
			late.barLine(); // the key came too late: nothing solved yet
			const bool startedOnTime = late.data->playingPattern.load() == PATTERN_B && late.data->soundPattern.load() != PATTERN_B;
			late.solve();
			late.soundSwitch->beginBlock(*late.engine);
			ok &= check(startedOnTime && late.data->soundPattern.load() == PATTERN_B,
						"a sound solved too late: the pattern starts on time, its sound follows as soon as it is ready");

			Model fromParameters;
			fromParameters.generation = own.data->soundGeneration.load();
			const bool stale = !own.soundSwitch->accepts(fromParameters.generation);
			own.data->soundGeneration.fetch_add(1); // PatternSoundSync wrote the pattern's sound into the parameters
			fromParameters.generation = own.data->soundGeneration.load();
			ok &= check(stale && own.soundSwitch->accepts(fromParameters.generation),
						"a model solved from the parameters before they hold the new sound is refused, a newer one taken");
			return ok;
		}
	}

	bool PatternSoundTest::run()
	{
		bool ok = soundsAreKept();
		ok &= sessionKeepsLiveEdits();
		ok &= activePatternOwnsTheSound();
		ok &= namesGoWithTheSound();
		ok &= soundSwitchesAtTheBar();
		return ok;
	}
}
