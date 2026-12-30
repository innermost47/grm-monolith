// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/Ear.h"
#include <algorithm>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	namespace
	{
		constexpr double MIDDLE_HZ = 1.3;
		constexpr double MEMORY_SECONDS = 0.1; // of the largest swing
	}

	double Ear::hear(double x, double wanted, double dt)
	{
		middle += 2.0 * PI * MIDDLE_HZ * dt * (x - middle);
		const double now = x - middle;
		deepest = std::max(deepest * (1.0 - dt / MEMORY_SECONDS), -now);
		back |= now < -least * deepest;
		double ratio = 0.0;
		if (back && last < 0.0 && now >= 0.0)
		{
			back = false;
			crossed[0] = crossed[1];
			crossed[1] = crossed[2];
			crossed[2] = clock - dt * now / (now - last);
			if (++count > 2)
				ratio = wanted * 0.5 * (crossed[2] - crossed[0]);
		}
		last = now;
		clock += dt;
		return ratio;
	}
}
