// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <cmath>

namespace instrument
{
	// Tells when something has been quiet for long enough to stop computing it. Its state is frozen, not
	// cleared: it resumes from what is left of it, under the threshold.
	class QuietGate
	{
	public:
		void prepare(double sampleRate, double holdSeconds)
		{
			hold = std::max(1, static_cast<int>(sampleRate * holdSeconds));
			wake();
		}
		void wake() { quiet = 0; }
		void rest() { quiet = hold; } // nothing is left to die away
		bool resting() const { return quiet >= hold; }
		void observe(double level, double threshold)
		{
			if (!(std::abs(level) < threshold))
				quiet = 0;
			else if (quiet < hold)
				++quiet;
		}

	private:
		int hold = 1, quiet = 0;
	};
}
