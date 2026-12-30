// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	// The way a sound travels, in samples, while what it leaves or meets moves: that gathers speed, slows down, and never catches up
	// with the sound itself. A length that left at once would break the wave, and faster than sound it would be heard backwards.
	class GlidingLength
	{
	public:
		void snap(double target)
		{
			value = target;
			speed = 0.0;
		}
		double toward(double target)
		{
			if (value == target)
				return value;
			const double left = target - value;
			speed += ROOM_LENGTH_GATHERING * (std::clamp(ROOM_LENGTH_SMOOTHING * left, -ROOM_FASTEST_MOVE, ROOM_FASTEST_MOVE) - speed);
			value += speed;
			if (std::abs(left) < ROOM_LENGTH_SETTLED && std::abs(speed) < ROOM_LENGTH_SETTLED)
				snap(target);
			return value;
		}

	private:
		double value = 0.0, speed = 0.0; // samples, samples per sample
	};
}
