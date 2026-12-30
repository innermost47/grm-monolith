// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <array>
#include "core/PlayerConstants.hpp"

namespace instrument
{
	// Which modules one musician plays.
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

		// Whoever plays the one plays the other, with all that each had already.
		void join(int a, int b)
		{
			if (a == b || together(a, b))
				return;
			const unsigned all = handsOf(a) | handsOf(b);
			const int musician = shares(a) ? who[at(a)] : shares(b) ? who[at(b)] : unknown(all);
			for (int m = 0; m < NUM_MODULES; ++m)
				if ((all >> m & 1u) != 0)
					who[at(m)] = musician;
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
		int unknown(unsigned but) const // a musician who plays nothing yet, elsewhere than there
		{
			for (int musician = 1; musician < player::MUSICIANS; ++musician)
			{
				bool taken = false;
				for (int m = 0; m < NUM_MODULES; ++m)
					taken |= (but >> m & 1u) == 0 && who[at(m)] == musician;
				if (!taken)
					return musician;
			}
			return player::MUSICIANS;
		}
	};
}
