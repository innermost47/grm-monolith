// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cmath>

namespace instrument
{
	// What the listener of a body receives for a push of 1 N on its bridge, pitch by pitch.
	struct BodyResponse
	{
		static constexpr double LOWEST_HZ = 20.0;
		static constexpr int PER_OCTAVE = 48, POINTS = 10 * PER_OCTAVE + 1;
		float pressure[POINTS]{}; // Pa

		static double hzOf(double point) { return LOWEST_HZ * std::exp2(point / PER_OCTAVE); }
		static double pointOf(double hz) { return PER_OCTAVE * std::log2(hz / LOWEST_HZ); }
		double at(double hz) const
		{
			const double point = pointOf(hz);
			if (!(point >= 0.0) || point >= POINTS - 1)
				return 0.0;
			const int below = static_cast<int>(point);
			return pressure[below] + (point - below) * (pressure[below + 1] - pressure[below]);
		}
	};
}
