// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <array>
#include "core/modules/PlayerConstants.hpp"

namespace instrument
{
	// Which modules one musician plays: one, or two percussions under his two hands (PlayerPairs).
	struct Players
	{
		std::array<int, NUM_MODULES> who{};

		// This module and those of the same musician, one bit each.
		unsigned handsOf(int module) const
		{
			unsigned all = 1u << module;
			if (module < NUM_MODULES && who[at(module)] != player::ALONE)
				for (int other = 0; other < NUM_MODULES; ++other)
					all |= who[at(other)] == who[at(module)] ? 1u << other : 0u;
			return all;
		}
		bool shares(int module) const { return handsOf(module) != 1u << module; }
		bool together(int a, int b) const { return a != b && (handsOf(a) >> b & 1u) != 0; }

		// Whoever plays the one plays the other. He has two hands: what either was tied to goes its own way.
		void join(int a, int b)
		{
			if (a == b || together(a, b))
				return;
			leave(a);
			leave(b);
			who[at(a)] = who[at(b)] = unknown();
		}
		void leave(int module)
		{
			who[at(module)] = player::ALONE;
			for (int m = 0; m < NUM_MODULES; ++m)
				if (!shares(m)) // nobody is left to share with
					who[at(m)] = player::ALONE;
		}

		bool operator==(const Players &other) const { return who == other.who; }
		bool operator!=(const Players &other) const { return !(*this == other); }

	private:
		static std::size_t at(int module) { return static_cast<std::size_t>(module); }
		int unknown() const // a musician who plays nothing yet
		{
			int musician = 1;
			while (musician < player::MUSICIANS && std::find(who.begin(), who.end(), musician) != who.end())
				++musician;
			return musician;
		}
	};
}
