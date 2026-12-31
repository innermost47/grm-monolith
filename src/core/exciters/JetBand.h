// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	// What of the pipe moves a jet that aims at one of its harmonics: a band around the note it was made for, without any lag there.
	class JetBand
	{
	public:
		void aim(double hz, double narrow, double sampleRate)
		{
			const double turn = std::tan(PI * std::min(hz / sampleRate, 0.45));
			loss = 1.0 / narrow;
			open = 1.0 / (1.0 + turn * (turn + loss));
			step = turn;
		}
		void rest() { band = low = 0.0; }
		double next(double x)
		{
			const double v = open * (band + step * (x - low)), w = low + step * v;
			band = 2.0 * v - band;
			low = 2.0 * w - low;
			return loss * v;
		}

	private:
		double step = 0.0, loss = 1.0, open = 1.0;
		double band = 0.0, low = 0.0;
	};
}
