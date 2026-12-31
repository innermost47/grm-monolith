// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/winds/SungNotesTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include "core/modules/ParameterRegistry.h"
#include "models/midi/Voicing.hpp"
#include "support/stage/ChangeStage.hpp"
#include "support/stage/PhraseStage.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		constexpr double SECOND = 2.0; // quarters
		constexpr double AT = 1.0, LASTS = 1.4, WATCHED = 0.25; // s: when the second note comes, how long both last, how long after it one listens
		constexpr double MOST = 6.0; // dB over the notes themselves, as for any change (ChangeJudge)

		struct Join { const char *name; double ends; }; // s, when the first note ends
		constexpr Join JOINS[] = {{"tied", AT + 0.05}, {"side by side", AT}, {"apart", AT - 0.03}, {"far apart", AT - 0.25}};

		std::vector<float> sung(const char *preset, Voicing voicing, const Phrase::Notes &notes)
		{
			PhraseStage stage(preset, true, [voicing](Settings &s) { s.values[std::string(ParameterRegistry::modulePrefix(0)) + "voicing"] = static_cast<float>(voicing); });
			Phrase phrase;
			phrase.enabled = true;
			phrase.chords = true;
			phrase.length = phrase.loopEnd = 8.0;
			phrase.loop = false;
			phrase.notes = notes;
			phrase.arrange();
			stage.data->phrases.set({0, 0}, phrase);
			return stage.play(0.0, LASTS * SECOND, RENDER_BLOCK_SIZE);
		}
	}

	bool SungNotesTest::run()
	{
		int heard = 0, all = 0;
		for (const auto &[preset, low] : {std::pair{"Man Singer", 48}, {"Woman Singer", 60}, {"Children Choir", 64}, {"Mongolian Throat", 45}})
		{
			std::map<int, double> bends; // of a note held by itself
			const auto alone = [&](int key)
			{
				if (const auto known = bends.find(key); known != bends.end())
					return known->second;
				const auto x = sung(preset, Voicing::MonoLegato, {{0.0, LASTS * SECOND, key, 0.7f}});
				return bends[key] = ChangeStage::bend(x, 0.0, LASTS);
			};
			for (const auto voicing : {Voicing::MonoLegato, Voicing::Mono, Voicing::Poly})
				for (const auto &join : JOINS)
					for (const int from : {low, low + 12})
						for (const int by : {1, 5, 12, 24, -1, -5, -12})
						{
							const auto x = sung(preset, voicing, {{0.0, join.ends * SECOND, from, 0.7f}, {AT * SECOND, (LASTS - AT) * SECOND, from + by, 0.7f}});
							double when = 0.0;
							const double usual = std::max(alone(from), alone(from + by));
							const double crackle = ChangeStage::crackle(x, join.ends - 0.002, AT + WATCHED, usual, &when, 1.0 / 60.0);
							++all;
							heard += crackle > MOST;
							if (crackle > MOST - 2.0)
								std::printf("  %s %s, %s, voicing %d: %d then %+d, %.1f dB after %.1f ms\n", crackle > MOST ? "[FAIL]" : "      ", preset, join.name, static_cast<int>(voicing), from, by, crackle, when);
						}
		}
		std::printf("  %d ways from a note to the next, %d heard\n", all, heard);
		return heard == 0;
	}
}
