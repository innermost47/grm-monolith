// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/modules/PlayerLinks.h"
#include <algorithm>
#include <cmath>
#include "core/drums/DrumConstants.hpp"
#include "core/gestures/KnobWriter.h"
#include "core/modules/ParameterRegistry.h"

namespace instrument
{
	Players PlayerLinks::read() const { return PlayerPairs::allowed(asked(), parts()); }

	Players PlayerLinks::asked() const
	{
		Players players;
		for (int m = 0; m < NUM_MODULES; ++m)
			players.who[static_cast<std::size_t>(m)] = static_cast<int>(std::lround(KnobWriter(state, ParameterRegistry::modulePrefix(m)).get(player::ID)));
		return players;
	}

	void PlayerLinks::write(const Players &players) const
	{
		const auto now = asked();
		for (int m = 0; m < NUM_MODULES; ++m)
			if (const auto i = static_cast<std::size_t>(m); now.who[i] != players.who[i])
				KnobWriter(state, ParameterRegistry::modulePrefix(m)).set(player::ID, players.who[i]);
	}

	PlayerPairs::Parts PlayerLinks::parts() const
	{
		PlayerPairs::Parts found{};
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			const KnobWriter knobs(state, ParameterRegistry::modulePrefix(m));
			found[static_cast<std::size_t>(m)] = PlayerPairs::partOf(static_cast<int>(std::lround(knobs.get("geom"))), static_cast<int>(std::lround(knobs.get("exciter"))), static_cast<int>(std::lround(knobs.get(drums::PARAMETER))));
		}
		return found;
	}

	std::array<float, NUM_MODULES> PlayerLinks::eachIn(const std::vector<float> &values, const char *suffix)
	{
		const auto &defs = ParameterRegistry::definitions();
		std::array<float, NUM_MODULES> found{};
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			const auto one = std::find_if(defs.begin(), defs.end(), [id = ParameterRegistry::modulePrefix(m) + std::string(suffix)](const ParamDef &def) { return def.id == id; });
			if (const auto at = static_cast<std::size_t>(one - defs.begin()); at < values.size())
				found[static_cast<std::size_t>(m)] = values[at];
		}
		return found;
	}

	void PlayerLinks::settleAnew() const { write(PlayerPairs::settled({}, {}, parts())); }

	void PlayerLinks::settle(const std::vector<float> &before) const
	{
		const auto players = asked();
		const auto who = eachIn(before, player::ID), bodies = eachIn(before, "geom"), exciters = eachIn(before, "exciter"), kinds = eachIn(before, drums::PARAMETER);
		PlayerPairs::Parts were{};
		for (std::size_t m = 0; m < were.size(); ++m)
		{
			if (std::lround(who[m]) != players.who[m])
				return; // that very change says who plays what
			were[m] = PlayerPairs::partOf(static_cast<int>(std::lround(bodies[m])), static_cast<int>(std::lround(exciters[m])), static_cast<int>(std::lround(kinds[m])));
		}
		if (const auto now = parts(); now != were)
			write(PlayerPairs::settled(players, were, now));
	}
}
