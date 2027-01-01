// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/sequencer/BarClock.hpp"

namespace instrument
{
	// What a singer does to a line by themselves. A hand beats time: each stop of the arm shakes the belly, so the pressure under the folds rises up to
	// the beat and falls back after it, most of all on the first of the bar. And the breath sinks as a sentence ends.
	class Phrasing
	{
	public:
		static double hand(const BarClock &clock);	// of the breath of the note, what the arm adds to it now
		static double swell(double since); // of that breath too: a held note opens, then thins, so many s after it began
		static double ending(const BarClock &clock); // how far the last syllable is let go, 0 to 1
		static constexpr double FALLS = 0.3, OPENS = 0.5; // of the breath, and of the gap in octaves, once it is (estimates)
	};
}
