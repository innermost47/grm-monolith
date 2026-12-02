// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/exciters/StrikePulse.h"
#include <algorithm>
#include <cmath>
#include "core/CoreConstants.hpp"

namespace instrument
{
	// F(t) = F_peak sin(pi t / Tc) for 0 <= t < Tc, with F_peak = pi J / (2 Tc) so that its integral is J.
	void StrikePulse::trigger(double impulse, double contactSeconds, double dt)
	{
		length = std::max(1, static_cast<int>(std::lround(contactSeconds / dt)));
		const double duration = length * dt;
		peak = PI * impulse / (2.0 * duration);
		index = 0;
	}

	void StrikePulse::stop()
	{
		index = length;
	}

	// Contact force (N) during this sample.
	double StrikePulse::next()
	{
		if (index >= length)
			return 0.0;
		const double value = peak * std::sin(PI * (index + 0.5) / length);
		++index;
		return value;
	}
}
