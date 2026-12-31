// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cmath>

namespace instrument
{
	// A pipe is cut again for a reed that has changed (ReedTuner): under a held note its new length comes with the knobs, not before them.
	class PullGlide
	{
	public:
		void rest() { now = lead = 0.0; }
		void from(double semitones) { now = lead = semitones; } // what the note still has of the pipe that was
		double left() const { return now; }
		bool advance(double seconds)
		{
			if (now == 0.0)
				return false;
			const double share = 1.0 - std::exp(-seconds / PACE);
			lead -= share * lead;
			now += share * (lead - now);
			if (std::abs(now) < THERE)
				rest();
			return true;
		}

	private:
		static constexpr double PACE = 0.012, THERE = 1e-4; // s, twice over, as KnobGlide; semitones
		double now = 0.0, lead = 0.0;
	};
}
