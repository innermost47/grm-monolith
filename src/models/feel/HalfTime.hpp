// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <bitset>
#include <cmath>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	// The strokes of a written rhythm that it leaves aside when it is played half as fast, bar by bar.
	struct HalfTime
	{
		double start = 0.0, step = 0.0; // quarters of the song: its first bar, and one step
		double loop = 0.0;				// quarters after which it comes again, 0 when something else comes
		std::bitset<SEQ_CAPACITY> aside;

		bool recedes(double quarter) const
		{
			if (step <= 0.0)
				return false;
			auto at = std::llround((quarter - start) / step);
			if (const auto turn = std::llround(loop / step); turn > 0)
				at = (at % turn + turn) % turn;
			return at >= 0 && at < static_cast<long long>(aside.size()) && aside[static_cast<std::size_t>(at)];
		}
	};
}
