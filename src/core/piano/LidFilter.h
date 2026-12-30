// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/bodies/NoteMap.hpp"

namespace instrument
{
	// Complementary low/high split at the solved lid transition.
	class LidFilter
	{
	public:
		// Under the lid of this instrument from now on, if it has one.
		void follow(const NoteMap &map)
		{
			there = map.soundboard != nullptr;
			coefficient = map.lidCoefficient;
			depth = map.lidDepth;
			if (!there)
				reset();
		}

		double tick(double input)
		{
			if (!there)
				return input;
			const double delta = (input - state) * coefficient;
			const double low = state + delta;
			state = low + delta;
			shadow += PICKUP_SMOOTHING * (depth - shadow);
			return input + shadow * (low - input);
		}

		void reset() { state = shadow = 0.0; }

	private:
		bool there = false;
		double coefficient = 0.0, depth = 0.0;
		double state = 0.0, shadow = 0.0;
	};
}
