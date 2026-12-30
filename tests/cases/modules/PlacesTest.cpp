// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/modules/PlacesTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>
#include "core/engine/Engine.h"
#include "core/mix/MixerChannels.h"
#include "core/bodies/NetworkSolver.h"
#include "core/modules/ParameterRegistry.h"
#include "core/rolls/PhrasePlayer.h"
#include "core/modules/PlaceConstants.hpp"
#include "core/modules/PlaceSolver.h"
#include "models/sequencer/SequencerData.h"
#include "support/measure/AllocationTracker.h"
#include "support/reference/TestConstants.hpp"
#include "support/measure/ToneSet.h"

namespace grmtest
{
	using namespace instrument;

	namespace
	{
		constexpr int PLACE = place::FRETS, LOW = 40, HIGH = 80, SPLIT = 60; // the two instruments share the keys there
		constexpr double DELAY = 0.01, NEAR = 1.0, FAR = 3.0, HEARD = 1e-4;	 // s, m, and the amplitude of something
		using Asked = std::vector<ToneSet::Asked>;

		// Four silent modules, and a set of two in the fifth place: the first near on the left, the second far on the right.
		Settings settingsOf(int pieces)
		{
			auto settings = ParameterRegistry::defaults();
			for (int m = 0; m < NUM_MODULES; ++m)
				settings.values.at(ParameterRegistry::modulePrefix(m) + "geom") = GEOM_OFF;
			const auto prefix = ParameterRegistry::modulePrefix(PLACE);
			const auto set = [&](const std::string &id, double value) { settings.values[prefix + id] = static_cast<float>(value); };
			set(place::PIECES_ID, pieces);
			set("out_mix", 1.0);
			set("keyboard", 1.0);
			set("key_low", LOW);
			set("key_high", HIGH);
			set("key_octave", 4.0); // as played
			set("distance", NEAR);
			set("piece1_pan", -1.0);
			set("piece1_key_high", SPLIT - 1);
			set("piece2_pan", 1.0);
			set("piece2_distance", FAR - NEAR);
			set("piece2_key_low", SPLIT);
			return settings;
		}

		struct Stage
		{
			std::unique_ptr<Engine> engine = std::make_unique<Engine>();
			std::shared_ptr<ToneSet> tones = std::make_shared<ToneSet>();
			std::unique_ptr<Model> model = std::make_unique<Model>();
			std::vector<float> left, right, stem; // of the last block
			bool ready = false;

			explicit Stage(const Settings &settings, unsigned stems = 0)
			{
				engine->seat(PLACE, tones);
				engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE, stems);
				// The application has no knob for that place yet: the solver only reads those it knows.
				ready = NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model);
				model->seats[PLACE - NUM_MODULES] = PlaceSolver::readSeat(settings, PLACE);
				PlaceSolver::design(RoomGeometry(settings["coup_room"]), DEFAULT_SAMPLE_RATE, *model);
				ready = ready && engine->updateModel(*model);
			}
			OutputBuses buses(int count)
			{
				left.assign(static_cast<std::size_t>(count), 0.0f);
				right = stem = left;
				OutputBuses out;
				out.mainLeft = left.data();
				out.mainRight = right.data();
				out.placeLeft[PLACE] = stem.data();
				return out;
			}
			void play(double seconds)
			{
				const int count = static_cast<int>(seconds * DEFAULT_SAMPLE_RATE);
				const auto out = buses(count);
				engine->beginBlock();
				engine->renderRange(out, 0, count);
				engine->endBlock();
			}
			// The first sample where something is heard, -1 for nothing at all.
			static int arrival(const std::vector<float> &x)
			{
				const auto first = std::find_if(x.begin(), x.end(), [](float v) { return std::abs(v) > HEARD; });
				return first == x.end() ? -1 : static_cast<int>(first - x.begin());
			}
			static double peak(const std::vector<float> &x)
			{
				double most = 0.0;
				for (float v : x)
					most = std::max(most, static_cast<double>(std::abs(v)));
				return most;
			}
		};

		int travel(double metres) { return static_cast<int>(metres / SPEED_OF_SOUND * DEFAULT_SAMPLE_RATE); }
	}

	bool PlacesTest::run()
	{
		bool ok = true;
		const auto check = [&ok](bool passed, const std::string &what)
		{
			std::printf("    [%s] %s\n", passed ? "ok" : "FAIL", what.c_str());
			ok &= passed;
		};

		{ // its keys, its set, its spots
			Stage empty(settingsOf(0)), stage(settingsOf(2), 1u << PLACE);
			if (!empty.ready || !stage.ready)
				return false;
			check(empty.model->room.spots == NUM_MODULES && !empty.engine->parts().acceptsStep(PLACE), "with nobody there, the room is that of the four modules");
			check(stage.model->room.spots == place::spot(PLACE, 1) + 1, "the room follows a set up to its last instrument");
			for (int key : {LOW - 1, HIGH + 1})
				stage.engine->noteOn(key, 0.8f);
			stage.play(0.05);
			check(stage.tones->asked.empty() && Stage::arrival(stage.left) < 0, "a key out of its share does not reach it");

			stage.engine->noteOn(50, 0.8f);
			stage.play(0.05);
			const int near = Stage::arrival(stage.left);
			check(stage.tones->asked == Asked{{0, 50, true, 0}}, "each key goes to the instrument of the set it belongs to");
			check(std::abs(near - travel(NEAR)) < 12 && Stage::peak(stage.left) > 2.0 * Stage::peak(stage.right), "the first is heard where it stands: near, on the left");
			check(Stage::arrival(stage.stem) >= 0 && stage.engine->getModulePeakL(PLACE) > 0.0f && stage.engine->getModulePeakL(0) == 0.0f, "it has its own output and its own meter");
			stage.engine->noteOff(50);
			stage.play(3.0); // until the room is silent
			stage.engine->noteOn(70, 0.8f);
			stage.play(0.05);
			check(std::abs(Stage::arrival(stage.right) - travel(FAR)) < 24 && Stage::peak(stage.right) > 1.5 * Stage::peak(stage.left), "the second is farther, on the right");
		}

		{ // the mixer, and what is not a number
			Stage stage(settingsOf(2));
			stage.engine->noteOn(50, 0.8f);
			stage.play(0.5);
			const double open = Stage::peak(stage.left);
			stage.engine->setHeard(MixerChannels::ALL & ~(1u << PLACE));
			stage.play(3.0);
			stage.play(0.1);
			const double muted = Stage::peak(stage.left);
			stage.engine->setHeard(MixerChannels::ALL);
			MixLevels moved;
			moved.places[PLACE] = 0.25;
			stage.engine->setLevels(moved);
			stage.play(0.5);
			stage.play(0.1);
			const double quarter = Stage::peak(stage.left);
			check(open > HEARD && muted < 1e-5 * open && std::abs(quarter / open - 0.25) < 0.08, "its mute and its fader are those of any strip");
			stage.tones->broken = true;
			stage.play(0.1);
			const bool finite = std::all_of(stage.left.begin(), stage.left.end(), [](float x) { return std::isfinite(x); });
			stage.engine->noteOn(50, 0.8f);
			stage.play(0.1);
			check(finite && Stage::peak(stage.left) > HEARD, "nonsense from it never reaches the output, and it plays again");
		}

		for (const bool rings : {false, true}) // it leaves in the middle of a note, then comes back
		{
			Stage stage(settingsOf(2)), empty(settingsOf(0));
			stage.tones->rings = rings;
			const auto steepest = [&stage]
			{
				double most = 0.0;
				for (std::size_t i = 1; i < stage.left.size(); ++i)
					most = std::max(most, static_cast<double>(std::abs(stage.left[i] - stage.left[i - 1])));
				return most;
			};
			stage.engine->noteOn(50, 0.8f);
			stage.play(1.0);
			stage.play(0.2);
			const double steady = steepest();
			stage.engine->updateModel(*empty.model);
			stage.play(0.2);
			const double leaving = steepest();
			const std::string who = rings ? "a bell" : "an instrument";
			check(steady > 0.0 && leaving < 1.3 * steady && stage.tones->resting() != rings, who + " leaves in the middle of a note, without a click");
			stage.play(3.0);
			stage.engine->updateModel(*empty.model);
			stage.play(0.1);
			check(Stage::peak(stage.left) < 1e-6 && !stage.engine->parts().acceptsStep(PLACE), "then nothing of " + who + " is left");
			stage.engine->noteOff(50);
			stage.engine->updateModel(*stage.model);
			stage.engine->noteOn(50, 0.8f);
			stage.play(0.1);
			check(Stage::peak(stage.left) > HEARD, "and " + who + " plays again when it comes back");
		}

		{ // its delay, to the sample, and the hand beside the track
			auto settings = settingsOf(2);
			settings.values["m5_note_delay"] = static_cast<float>(1000.0 * DELAY);
			settings.values["m5_key_octave"] = 5.0f; // one octave up
			Stage stage(settings);
			stage.engine->noteOn(70, 0.5f);
			stage.play(0.05);
			stage.engine->noteOff(70);
			stage.engine->pressSequencerKey(PLACE, 72, 0.5f);
			stage.engine->noteOn(60, 0.5f); // which plays 72 too
			stage.play(0.05);
			const auto written = stage.tones->asked.size();
			stage.engine->releaseSequencerKey(PLACE, 72);
			const bool kept = stage.tones->asked.size() == written;
			stage.engine->noteOff(60);
			stage.play(0.05);
			const auto &asked = stage.tones->asked;
			const long long late = std::llround(DELAY * DEFAULT_SAMPLE_RATE), block = std::llround(0.05 * DEFAULT_SAMPLE_RATE);
			check(asked.size() > 2 && asked[0].note == 82 && asked[1] == ToneSet::Asked{1, 72, true, block - late}, "a delayed key is felt to the sample, an octave up when asked");
			check(kept && asked.back() == ToneSet::Asked{1, 72, false, asked.back().at} && stage.tones->resting(), "a note held by the hand and by the track lasts as long as both");
		}

		{ // its track: chords, then a line that slides; nothing is allocated
			Stage stage(settingsOf(2));
			auto data = std::make_unique<SequencerData>();
			PatternCue cue(*data);
			PhrasePlayer player(*data, cue);
			data->tracks[PLACE].running.store(true);
			Phrase phrase;
			phrase.enabled = phrase.chords = true;
			phrase.notes = {{0.0, 0.5, 50}, {0.0, 0.5, 70}, {1.0, 0.75, 52}, {1.5, 0.5, 55}};
			data->phrases.set({0, PLACE}, phrase);
			cue.enter(0);
			TransportState transport;
			transport.playing = true;
			const int beat = static_cast<int>(DEFAULT_SAMPLE_RATE * SECONDS_PER_MINUTE / transport.bpm);
			std::size_t allocated = 0; // by the engine alone
			const auto play = [&](int beats)
			{
				const auto out = stage.buses(beats * beat);
				AllocationTracker::begin();
				for (int at = 0; at < beats * beat; at += RENDER_BLOCK_SIZE)
				{
					auto now = transport;
					now.ppq = static_cast<double>(at) / beat;
					OutputBuses here;
					here.mainLeft = out.mainLeft + at;
					here.mainRight = out.mainRight + at;
					stage.engine->beginBlock(now);
					player.render(*stage.engine, here, now, DEFAULT_SAMPLE_RATE, 0, std::min(RENDER_BLOCK_SIZE, beats * beat - at));
					stage.engine->endBlock();
				}
				allocated += AllocationTracker::end();
			};
			play(1);
			const auto &asked = stage.tones->asked;
			check(asked.size() == 4 && asked[0].press && asked[1].press && asked[0].at == asked[1].at && !asked[2].press && !asked[3].press, "its track holds two notes together");
			play(3);
			player.stop(*stage.engine);
			stage.tones->asked.clear();
			stage.tones->slides = true;
			phrase.chords = false;
			data->phrases.set({0, PLACE}, phrase);
			play(2);
			const auto pressed = std::count_if(asked.begin(), asked.end(), [](const ToneSet::Asked &a) { return a.press && a.note == 55; });
			const auto first = std::count_if(asked.begin(), asked.end(), [](const ToneSet::Asked &a) { return a.press && a.note == 52; });
			check(first == 1 && pressed == 0, "as one line, a note that overlaps slides into the next");
			check(allocated == 0, "no memory is asked for while it plays");
		}

		{ // the tracks nobody plays leave no trace in a session, the others come back
			auto data = std::make_unique<SequencerData>(), again = std::make_unique<SequencerData>();
			const auto tracksOf = [](const juce::XmlElement &xml)
			{
				int count = 0;
				for (const auto *track : xml.getChildWithTagNameIterator("TRACK"))
					count = std::max(count, 1 + track->getIntAttribute("index"));
				return count;
			};
			data->steps({0, 0})[0].gate.store(true);
			const auto blank = data->toXml();
			check(tracksOf(*blank) == place::SEATED && tracksOf(*blank->getChildByName("PATTERN")) == place::SEATED, "a session has the tracks of those who sit there");
			data->steps({0, PLACE})[3].gate.store(true);
			data->tracks[PLACE].mute.store(true);
			again->fromXml(*data->toXml());
			check(again->steps({0, PLACE})[3].gate.load() && again->tracks[PLACE].mute.load(), "what is written on the fifth track comes back");
			again->fromXml(*blank);
			check(!again->steps({0, PLACE})[3].gate.load() && !again->tracks[PLACE].mute.load(), "and goes away with the next session");
		}
		return ok;
	}
}
