// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/PlayerLinks.h"
#include <algorithm>
#include <cmath>
#include "core/DrumConstants.hpp"
#include "core/KnobWriter.h"
#include "core/ParameterRegistry.h"

namespace instrument
{
	Players PlayerLinks::read() const
	{
		Players players;
		for (int m = 0; m < NUM_MODULES; ++m)
			players.who[static_cast<std::size_t>(m)] = static_cast<int>(std::lround(KnobWriter(state, ParameterRegistry::modulePrefix(m)).get(player::ID)));
		return players;
	}

	void PlayerLinks::write(const Players &players) const
	{
		const auto now = read();
		for (int m = 0; m < NUM_MODULES; ++m)
			if (const auto i = static_cast<std::size_t>(m); now.who[i] != players.who[i])
				KnobWriter(state, ParameterRegistry::modulePrefix(m)).set(player::ID, players.who[i]);
	}

	PlayerPairs::Drums PlayerLinks::drums() const
	{
		PlayerPairs::Drums found{};
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			const KnobWriter knobs(state, ParameterRegistry::modulePrefix(m));
			found[static_cast<std::size_t>(m)] = PlayerPairs::drumOf(static_cast<float>(knobs.get("geom")), static_cast<float>(knobs.get(drums::PARAMETER)));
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

	void PlayerLinks::settleAnew() const { write(PlayerPairs::settled({}, {}, drums())); }

	void PlayerLinks::settle(const std::vector<float> &before) const
	{
		const auto players = read();
		const auto who = eachIn(before, player::ID), bodies = eachIn(before, "geom"), kinds = eachIn(before, drums::PARAMETER);
		PlayerPairs::Drums were{};
		for (std::size_t m = 0; m < were.size(); ++m)
		{
			if (std::lround(who[m]) != players.who[m])
				return; // that very change says who plays what
			were[m] = PlayerPairs::drumOf(bodies[m], kinds[m]);
		}
		if (const auto now = drums(); now != were)
			write(PlayerPairs::settled(players, were, now));
	}
}
