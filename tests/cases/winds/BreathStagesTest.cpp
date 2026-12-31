// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/winds/BreathStagesTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "core/winds/BreathKnobs.hpp"
#include "core/winds/FluteConstants.hpp"
#include "support/stage/Flutist.h"

namespace grmtest
{
	bool BreathStagesTest::run()
	{
		using namespace instrument;
		constexpr double MARGIN = 0.12, STRIDE = 0.05; // of the breath, around the lines that are drawn
		bool ok = true;
		for (int id = FluteFree + 1; id < FluteCount; ++id)
			for (int from : {-7, 0, 7})
				for (double velocity : {0.4, 0.8})
				{
					Flutist who(id);
					who.set(flutes::LEAP_ID, 0.0);
					who.HeldNote::play(who.note() + from, velocity);
					const double hz = who.hz() * std::exp2(from / 12.0);
					double breath = 0.5;
					const auto leapt = [&](double blown) // little by little, as a player goes there
					{
						Flutist::Sound x;
						for (const double from = breath; breath != blown;)
						{
							breath = blown > from ? std::min(blown, breath + STRIDE) : std::max(blown, breath - STRIDE);
							who.hand().blown = breath;
							x = who.settle(0.0);
						}
						const double own = HeldNote::partial(x, hz);
						return HeldNote::partial(x, 2.0 * hz) > own || HeldNote::partial(x, 3.0 * hz) > own;
					};
					const bool stopped = flutes::SPECS[id].geom == GEOM_CLOSED_TUBE;
					const double climbs = flutes::CLIMBS_AT[stopped], falls = flutes::FALLS_AT[stopped];
					const bool under = leapt(climbs - MARGIN), over = leapt(climbs + MARGIN), kept = leapt(falls + MARGIN), back = leapt(falls - MARGIN);
					const bool right = !under && over && kept && !back;
					ok &= right;
					if (!right)
						std::printf("  [FAIL] %s %+d at %.1f: %d under the line, %d over it, %d on its way down, %d once under\n", flutes::SPECS[id].name, from, velocity, under, over, kept, back);
				}
		std::printf("  [%s] every flute climbs and comes back where the lines are drawn\n", ok ? "ok" : "FAIL");
		return ok;
	}
}
