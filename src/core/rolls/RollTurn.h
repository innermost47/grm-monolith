// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <cmath>
#include "core/rolls/RollConstants.hpp"

namespace instrument
{
	// Whether a hand goes into a roll, stroke by stroke. Once it has started it goes to its end, whatever happens; the energy it took must
	// come back before the next one.
	class RollTurn
	{
	public:
		void rest() { *this = {}; }
		// id, start, rank: those of the stroke. reach: the last rank that is played. crowd: 0 when the others leave room, 1 when they are
		// everywhere. quarter, end: where in the song it is, and the stroke that the roll falls on.
		bool plays(int id, bool start, double rank, double reach, double crowd, double quarter, double end)
		{
			if (quarter < when - 1.0e-6)
				rest(); // the song moved back
			if (rolling == id && quarter < until)
				return true;
			const double spent = roll::SPENT * std::exp(-(quarter - when) / roll::RESTS);
			if (!start || rank + roll::CROWDED * crowd + spent > reach)
				return false;
			rolling = id;
			when = quarter;
			until = end - 1.0e-6;
			return true;
		}
		bool busy(double quarter) const { return quarter >= when && quarter < until; } // the hands are in it

	private:
		int rolling = 0;
		double when = -1.0e9, until = -1.0e9;
	};
}
