// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/PlayerPairs.h"
#include <cmath>
#include "models/ModuleGeom.hpp"

namespace instrument
{
	int PlayerPairs::drumOf(float body, float drum) { return std::lround(body) == GEOM_MEMBRANE ? static_cast<int>(std::lround(drum)) : static_cast<int>(DrumFree); }

	bool PlayerPairs::belong(int drum, int other)
	{
		for (const auto &pair : player::PAIRS)
			if ((drum == pair[0] && other == pair[1]) || (drum == pair[1] && other == pair[0]))
				return true;
		return false;
	}

	Players PlayerPairs::settled(Players players, const Drums &before, const Drums &now)
	{
		const auto partner = [](const Drums &drums, int module, const auto &accepts)
		{
			for (int other = 0; other < NUM_MODULES; ++other)
				if (other != module && belong(drums[static_cast<std::size_t>(module)], drums[static_cast<std::size_t>(other)]) && accepts(other))
					return other;
			return -1;
		};
		const auto changed = [&](int m) { return before[static_cast<std::size_t>(m)] != now[static_cast<std::size_t>(m)]; };
		// One of a pair that is something else now goes its own way; a tie that a hand made stays.
		const auto were = players;
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			const auto beside = [&](int other) { return were.together(m, other); };
			if (changed(m) && partner(before, m, beside) >= 0 && partner(now, m, beside) < 0)
				players.leave(m);
		}
		for (int m = 0; m < NUM_MODULES; ++m)
			if (changed(m) && !players.shares(m))
				if (const int other = partner(now, m, [&](int one) { return !players.shares(one); }); other >= 0)
					players.join(m, other);
		return players;
	}
}
