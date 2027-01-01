// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/winds/voice/VoiceFleshTest.h"
#include <cstdio>
#include <future>
#include <iterator>
#include <string>
#include "support/stage/BareMouth.hpp"

namespace grmtest
{
	namespace
	{
		struct Body { const char *name; VoiceFlesh flesh; };
		// A person, then each matter at its two ends, as the knobs give them, then all together.
		constexpr Body BODIES[] = {
			{"a person", {}}, {"a narrow larynx", {0.5}}, {"a wide larynx", {2.0}}, {"a narrow throat", {1.0, 0.5}}, {"a wide throat", {1.0, 2.0}}, {"bone", {1.0, 1.0, 0.0}}, {"jelly", {1.0, 1.0, 4.0}},
			{"no chest", {1.0, 1.0, 1.0, 0.0}}, {"all chest", {1.0, 1.0, 1.0, 1.0}}, {"four pairs far apart", {1.0, 1.0, 1.0, 0.2, 4, 1.0}}, {"light folds", {1.0, 1.0, 1.0, 0.2, 1, 0.02, 0.3}}, {"heavy folds", {1.0, 1.0, 1.0, 0.2, 1, 0.02, 3.0}},
			{"ringing folds", {1.0, 1.0, 1.0, 0.2, 1, 0.02, 1.0, 0.1}}, {"limp folds", {1.0, 1.0, 1.0, 0.2, 1, 0.02, 1.0, 2.5}}, {"soft edges", {1.0, 1.0, 1.0, 0.2, 1, 0.02, 1.0, 1.0, 0.1}}, {"hard edges", {1.0, 1.0, 1.0, 0.2, 1, 0.02, 1.0, 1.0, 10.0}},
			{"everything wide and heavy", {2.0, 2.0, 4.0, 1.0, 4, 1.0, 3.0, 2.5, 10.0}}, {"everything narrow and light", {0.5, 0.5, 0.0, 0.0, 4, 1.0, 0.3, 0.1, 0.1}}};
		constexpr int COUNT = static_cast<int>(std::size(BODIES)), CREW = 6;
		constexpr double LOUDEST = 1.0, FAINTEST = -95.0; // a plain voice peaks at 0.13; dB
		constexpr double JUMP = 2.0;					  // of the largest step a steady voice makes between two samples

		bool check(bool condition, const std::string &what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what.c_str());
			return condition;
		}

		void sing(BareMouth &mouth, double seconds) { mouth.speak(seconds, 3.0 * mouth.person().threshold()); }

		std::string wrong(int from)
		{
			std::string told;
			for (int i = from; i < COUNT; i += CREW)
				for (int who = 0; who < 3; ++who)
				{
					BareMouth mouth(who);
					mouth.flesh = BODIES[i].flesh;
					mouth.says().say({SpokenSounds::find("a"), 0.0, 0.3});
					mouth.says().say({SpokenSounds::find("t"), 0.3, 0.37});
					mouth.says().say({SpokenSounds::find("a"), 0.37, Diction::UNKNOWN});
					sing(mouth, 0.05);
					sing(mouth, 0.6);
					if (mouth.crest() > LOUDEST || mouth.level(0.5, 0.65) < FAINTEST)
						told += std::string(" ") + BODIES[i].name + ", " + std::to_string(who) + ": peak " + std::to_string(mouth.crest()) + ", " + std::to_string(mouth.level(0.5, 0.65)) + " dB;";
				}
			return told;
		}

		// Three more pairs of folds come under a held note, then leave it.
		bool comesAndGoes()
		{
			BareMouth mouth(1);
			mouth.says().say({SpokenSounds::find("a"), 0.0, Diction::UNKNOWN});
			sing(mouth, 0.05);
			sing(mouth, 0.55);
			const double alone = mouth.level(0.4, 0.6), steady = mouth.step(0.4, 0.6);
			mouth.flesh.pairs = VoiceFlesh::MOST_PAIRS;
			sing(mouth, 0.6);
			const double many = mouth.level(1.0, 1.2), loud = mouth.step(1.0, 1.2), coming = mouth.step(0.6, 0.65);
			mouth.flesh.pairs = 1;
			sing(mouth, 0.8);
			const double left = mouth.level(1.8, 2.0), leaving = mouth.step(1.2, 1.25);
			const double most = JUMP * std::max(steady, loud);
			return check(many > alone + 3.0 && std::abs(left - alone) < 3.0 && coming < most && leaving < most,
				"three more pairs are heard, " + std::to_string(many - alone) + " dB, and leave the voice as it was, without a jump: steps of " + std::to_string(coming) + " and " + std::to_string(leaving) + ", " + std::to_string(std::max(steady, loud)) + " in a held note");
		}
	}

	bool VoiceFleshTest::run()
	{
		std::future<std::string> crew[CREW];
		for (int i = 0; i < CREW; ++i)
			crew[i] = std::async(std::launch::async, wrong, i);
		const bool ok = comesAndGoes();
		std::string told;
		for (auto &one : crew)
			told += one.get();
		return ok & check(told.empty(), std::to_string(COUNT) + " bodies, three people: all are heard and none runs away" + told);
	}
}
