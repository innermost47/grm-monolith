// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/midi/HesitationTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
#include "core/player/HesitantHand.h"
#include "core/player/HesitationConstants.hpp"
#include "core/strings/sympathetic/ChikariConstants.hpp"
#include "models/bodies/ExciterType.hpp"
#include "models/strings/StringSet.hpp"
#include "support/render/OfflineRenderer.h"
#include "support/render/PresetSound.h"
#include "support/stage/HeldNote.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		constexpr double SOFT = 0.08, LOUD = 0.8;
		constexpr int STROKES = 16;
		constexpr double LOST = 14.0; // dB under the others: from there, a note is missing

		bool check(bool condition, const char *what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what);
			return condition;
		}

		// `flutters`: dB that what is held moves by, at least, for the most unsure hand; 0 for what rings by itself, or for a reed, which hardly knows how to play half a note.
		struct Case { const char *preset; int key; bool differs; double flutters; };
		constexpr Case CASES[] = {{"Man Singer", 50, true, 1.0}, {"Woman Singer", 62, true, 1.0}, {"Kargyraa", 43, true, 0.5}, {"Bansuri", 69, true, 0.8},
			{"Didgeridoo", 36, false, 0.0}, {"Duduk", 62, false, 0.0}, {"Clarinet", 62, false, 0.0}, {"Sitar", 62, true, 0.0}, {"Guzheng", 60, true, 0.0}, {"Piano", 60, true, 0.0}, {"Djembe", 60, true, 0.0}};

		struct Spread { double sd = 0.0, least = 0.0; };

		Spread spreadOf(const std::vector<double> &levels)
		{
			Spread s;
			double mean = 0.0, square = 0.0;
			for (double v : levels)
				mean += v / static_cast<double>(levels.size());
			for (double v : levels)
			{
				square += (v - mean) * (v - mean) / static_cast<double>(levels.size());
				s.least = std::min(s.least, v - mean);
			}
			s.sd = std::sqrt(square);
			return s;
		}

		Spread strokes(const Case &one, double hesitation)
		{
			HeldNote who;
			who.load(one.preset);
			who.set(hesitation::ID, hesitation);
			std::vector<double> levels;
			for (int n = 0; n < STROKES; ++n)
			{
				who.at(n);
				who.play(one.key, SOFT);
				who.hear(0.03);
				levels.push_back(HeldNote::level(who.hear(0.3)));
			}
			return spreadOf(levels);
		}

		double flutter(HeldNote &who)
		{
			std::vector<double> levels;
			for (int n = 0; n < 40; ++n)
				levels.push_back(HeldNote::level(who.hear(0.05)));
			return spreadOf(levels).sd;
		}

		double held(const Case &one, double hesitation, double wheel = 0.0)
		{
			HeldNote who;
			who.load(one.preset);
			who.set(hesitation::ID, hesitation);
			who.set("breathing", 0.0);
			who.hand().vibrato = wheel;
			who.play(one.key, SOFT);
			who.hear(0.6);
			return flutter(who);
		}

		bool soft(const Case &one)
		{
			const auto sure = strokes(one, 0.0), human = strokes(one, hesitation::HUMAN), most = strokes(one, 100.0);
			const double calm = held(one, 0.0), trembles = held(one, 100.0);
			std::printf("  %-12s strokes differ by %.1f, %.1f and %.1f dB at 0, %.0f and 100 %%, the weakest %.1f dB under; held, %.1f then %.1f dB\n", one.preset, sure.sd, human.sd, most.sd, hesitation::HUMAN, most.least, calm, trembles);
			return check(!one.differs || (human.sd > sure.sd + 0.3 && most.sd > human.sd), "played softly, no two notes are alike")
				& check(most.least > -LOST && human.least > -LOST, "and none is lost")
				& check(std::sqrt(std::max(0.0, trembles * trembles - calm * calm)) > one.flutters || one.flutters == 0.0, /* the instrument moves by itself too: what is not linked adds in squares */
				 "what is held looks for its strength");
		}

		// Not a bit of it changes.
		bool loud(const Case &one)
		{
			HeldNote::Sound sounds[2];
			for (int k : {0, 1})
			{
				HeldNote who;
				who.load(one.preset);
				who.set(hesitation::ID, 100.0 * k);
				who.play(one.key, LOUD);
				sounds[k] = who.hear(0.4);
			}
			return sounds[0] == sounds[1];
		}

		// The wheel takes the breath in hand: the voice is sure again.
		bool pushed()
		{
			const Case &singer = CASES[0];
			const double alone = held(singer, 100.0), helped = held(singer, 100.0, 1.0);
			std::printf("  %s: %.1f dB with a soft breath, %.1f dB once the wheel pushes it\n", singer.preset, alone, helped);
			return check(helped < 0.6 * alone, "pushed by the wheel, the breath is sure");
		}

		// What is written falls the same each time it is played, wherever the music was started from.
		bool written()
		{
			const auto strike = [](int key, int module, double ppq, std::uint64_t before)
			{
				HesitantHand hand;
				hand.strike(SOFT, 1.0, HesitantHand::occasion(key, module, ppq, before));
				return hand.struck();
			};
			bool ok = strike(60, 0, 12.5, 3) == strike(60, 0, 12.5, 900);
			ok &= strike(60, 0, 12.5, 3) != strike(64, 0, 12.5, 3) && strike(60, 0, 12.5, 3) != strike(60, 1, 12.5, 3) && strike(60, 0, 12.5, 3) != strike(60, 0, 13.5, 3);
			ok &= strike(60, 0, -1.0, 3) != strike(60, 0, -1.0, 4);
			return check(ok, "a written stroke always falls the same, the notes of a chord each in their way");
		}

		// No factory sound is bowed yet: the strings of a violin are. The pressure of a bow says little of how loud they are, its speed does.
		bool bowed()
		{
			const auto swing = [](double hesitation)
			{
				HeldNote who;
				who.set("geom", GEOM_STRING);
				who.set("string_set", Violin);
				who.set("exciter", ExciterBow);
				who.set(hesitation::ID, hesitation);
				who.play(67, SOFT);
				who.hear(1.5); // the string has to be caught first
				return flutter(who);
			};
			const double calm = swing(0.0), trembles = swing(100.0);
			std::printf("  a bowed string moves by %.2f, then %.2f dB\n", calm, trembles);
			return check(trembles > calm + 0.3, "an arm that hardly presses its bow looks for its strength");
		}

		// The whole engine: a soft chord repeated while the music plays, then all of it once more.
		bool replayed()
		{
			RenderScenario song;
			song.durationSeconds = 4.0;
			song.playing = true;
			for (const auto &[id, value] : PresetSound::load("Piano"))
				song.parameterOverrides.emplace_back(id, value);
			song.parameterOverrides.emplace_back("m1_" + std::string(hesitation::ID), 100.0f);
			for (int beat = 0; beat < 7; ++beat)
				for (int key : {48, 55, 64})
				{
					song.events.push_back(ScenarioEvent::noteOn(0.5 * beat, key, static_cast<float>(SOFT)));
					song.events.push_back(ScenarioEvent::noteOff(0.5 * beat + 0.4, key));
				}
			const auto first = OfflineRenderer().render(song), again = OfflineRenderer().render(song);
			return check(!first.empty() && first == again, "the same music, played again from its start, is the same sound");
		}

		// The chikari of a sitar, that no voice plays: the engine strikes them itself.
		bool drones()
		{
			const auto strokes = [](float hesitation)
			{
				RenderScenario song;
				song.durationSeconds = 0.5 * STROKES;
				for (const auto &[id, value] : PresetSound::load("Sitar"))
					song.parameterOverrides.emplace_back(id, value);
				song.parameterOverrides.emplace_back("m1_" + std::string(hesitation::ID), hesitation);
				for (int n = 0; n < STROKES; ++n)
				{
					song.events.push_back(ScenarioEvent::noteOn(0.5 * n, chikari::SWEEP, static_cast<float>(SOFT)));
					song.events.push_back(ScenarioEvent::noteOff(0.5 * n + 0.2, chikari::SWEEP));
				}
				const auto sound = OfflineRenderer().render(song);
				std::vector<double> levels;
				const auto step = static_cast<std::size_t>(0.5 * DEFAULT_SAMPLE_RATE) * 2;
				for (std::size_t n = 0; n + step / 2 <= sound.size() && levels.size() < STROKES; n += step)
					levels.push_back(HeldNote::level({sound.begin() + static_cast<std::ptrdiff_t>(n), sound.begin() + static_cast<std::ptrdiff_t>(n + step / 2)}));
				return spreadOf(levels).sd;
			};
			const double sure = strokes(0.0f), unsure = strokes(100.0f);
			std::printf("  the chikari differ by %.1f, then %.1f dB\n", sure, unsure);
			return check(unsure > sure + 0.5, "the drones a sitar player strikes hesitate with their hand");
		}

		bool law()
		{
			bool ok = HesitantHand::unsure(hesitation::SURE) == 0.0 && HesitantHand::unsure(1.0) == 0.0 && HesitantHand::unsure(0.0) == 1.0;
			for (double v = 0.0; v < hesitation::SURE; v += 0.05)
				ok &= HesitantHand::unsure(v) > HesitantHand::unsure(v + 0.05);
			return check(ok, "the softer, the less sure, down from half of the strength");
		}
	}

	bool HesitationTest::run()
	{
		bool ok = law() & written() & pushed() & bowed() & replayed() & drones(), firm = true;
		for (const auto &one : CASES)
		{
			ok &= soft(one);
			firm &= loud(one);
		}
		return ok & check(firm, "a firm hand does exactly what it did");
	}
}
