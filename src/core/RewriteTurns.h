// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <map>

namespace instrument
{
	// Which bars a take has started again, and in which turn of the loop: a bar goes once a turn, at the first note the hands play in it.
	class RewriteTurns
	{
	public:
		// `since`: when this turn of the bar began, quarter notes of the song. True the first time.
		bool enters(int bar, double since)
		{
			const auto [entry, first] = begun.try_emplace(bar, since);
			if (first)
				return true;
			if (since - entry->second < TURN)
				return false;
			entry->second = since;
			return true;
		}
		void clear() { begun.clear(); }

	private:
		static constexpr double TURN = 0.01; // quarter notes: what rounding may do to one moment
		std::map<int, double> begun;
	};
}
