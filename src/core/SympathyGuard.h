// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <cmath>

namespace instrument
{
	// One external send to one resonating body. Watch its response before the voice compressor.
	// Reducing the force leaves the body free to decay, even when the input itself is muted.
	class SympathyGuard
	{
	public:
		void prepare(double rate)
		{
			window = std::max(1, static_cast<int>(std::round(rate * 0.01)));
			reset();
		}

		void reset()
		{
			remaining = window;
			hot = rising = quiet = 0;
			blocked = false;
			level = 1.0;
			response = previous = incoming = lastInput = 0.0;
		}

		double advance(double signal, double answer)
		{
			incoming += signal * signal;
			response += answer * answer;
			if (--remaining == 0)
			{
				const double power = response / window, input = incoming / window;
				if (blocked)
				{
					// Both the return and the source must settle for half a second before reconnection.
					quiet = power < REST && input < REST ? quiet + 1 : 0;
					if (quiet >= 50)
						blocked = false;
				}
				else
				{
					// A short impact may be loud. Sustained overload or a growing return needs intervention.
					hot = power > HOT ? hot + 1 : 0;
					rising = power > RISING && power > previous * 1.12 && input > lastInput * 0.9 ? rising + 1 : 0;
					if (power > 1.0 || hot >= 4 || rising >= 6)
					{
						blocked = true;
						quiet = hot = rising = 0;
					}
				}
				previous = power;
				lastInput = input;
				response = incoming = 0.0;
				remaining = window;
			}
			// Five milliseconds down, one hundred milliseconds up.
			level = blocked ? std::max(0.0, level - 2.0 / window) : std::min(1.0, level + 0.1 / window);
			return level;
		}

	private:
		static constexpr double HOT = 0.25 * 0.25, RISING = 0.02 * 0.02, REST = 0.002 * 0.002; // mean square, full scale
		int window = 1, remaining = 1, hot = 0, rising = 0, quiet = 0;
		bool blocked = false;
		double level = 1.0, response = 0.0, previous = 0.0, incoming = 0.0, lastInput = 0.0;
	};
}
