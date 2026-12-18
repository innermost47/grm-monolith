// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/NoteMap.hpp"

namespace instrument
{
	// Complementary low/high split at the solved lid transition.
	class LidFilter
	{
	public:
		double tick(double input, const NoteMap &map)
		{
			if (!map.soundboard)
			{
				reset();
				return input;
			}
			const double delta = (input - state) * map.lidCoefficient;
			const double low = state + delta;
			state = low + delta;
			shadow += PICKUP_SMOOTHING * (map.lidDepth - shadow);
			return input + shadow * (low - input);
		}

		void reset() { state = shadow = 0.0; }

	private:
		double state = 0.0, shadow = 0.0;
	};
}
