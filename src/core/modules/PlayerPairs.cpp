// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/modules/PlayerPairs.h"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"

namespace instrument
{
	PlayerPart PlayerPairs::partOf(int body, int exciter, int drum)
	{
		const bool solid = body != GEOM_OFF && body != GEOM_STRING && body != GEOM_VOCAL_TRACT;
		return {body == GEOM_MEMBRANE ? drum : static_cast<int>(DrumFree), solid && (exciter == ExciterStrike || exciter == ExciterShake)};
	}

	bool PlayerPairs::belong(const PlayerPart &one, const PlayerPart &other)
	{
		for (const auto &pair : player::PAIRS)
			if (one.percussion && other.percussion && ((one.drum == pair[0] && other.drum == pair[1]) || (one.drum == pair[1] && other.drum == pair[0])))
				return true;
		return false;
	}

	Players PlayerPairs::allowed(const Players &asked, const Parts &parts)
	{
		Players found;
		const auto of = [&](int m) -> const PlayerPart & { return parts[static_cast<std::size_t>(m)]; };
		for (const bool belonging : {true, false}) // of more than two, those that belong together stay
			for (int m = 0; m < NUM_MODULES; ++m)
				for (int other = m + 1; other < NUM_MODULES; ++other)
					if (asked.together(m, other) && of(m).percussion && of(other).percussion && !found.shares(m) && !found.shares(other) && (!belonging || belong(of(m), of(other))))
						found.who[static_cast<std::size_t>(m)] = found.who[static_cast<std::size_t>(other)] = asked.who[static_cast<std::size_t>(m)];
		return found;
	}

	Players PlayerPairs::settled(Players players, const Parts &before, const Parts &now)
	{
		const auto partner = [](const Parts &parts, int module, const auto &accepts)
		{
			for (int other = 0; other < NUM_MODULES; ++other)
				if (other != module && belong(parts[static_cast<std::size_t>(module)], parts[static_cast<std::size_t>(other)]) && accepts(other))
					return other;
			return -1;
		};
		const auto changed = [&](int m) { return before[static_cast<std::size_t>(m)] != now[static_cast<std::size_t>(m)]; };
		// One of a pair that is something else now goes its own way; a tie that a hand made stays.
		const auto were = players = allowed(players, before);
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			const auto beside = [&](int other) { return were.together(m, other); };
			if (changed(m) && partner(before, m, beside) >= 0 && partner(now, m, beside) < 0)
				players.leave(m);
		}
		players = allowed(players, now);
		for (int m = 0; m < NUM_MODULES; ++m)
			if (changed(m) && !players.shares(m))
				if (const int other = partner(now, m, [&](int one) { return !players.shares(one); }); other >= 0)
					players.join(m, other);
		return players;
	}
}
