// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/exciters/StrikePulse.h"
#include <cmath>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	namespace
	{
		constexpr double TIME_CONSTANTS = 4.0; // of the pulse in one contact
		constexpr double LAST_TIME_CONSTANT = 16.0; // 120 dB under the peak
	}

	void StrikePulse::trigger(double impulse, double contactSeconds, double dt)
	{
		const double tau = contactSeconds / TIME_CONSTANTS;
		decay = std::exp(-dt / tau);
		rise = impulse * (1.0 - decay) / (decay * dt); // so that the samples sum to the impulse
		force = 0.0;
		remaining = static_cast<int>(std::ceil(LAST_TIME_CONSTANT * tau / dt));
	}

	void StrikePulse::stop()
	{
		remaining = 0;
	}

	// Contact force (N) during this sample.
	double StrikePulse::next()
	{
		if (remaining <= 0)
			return 0.0;
		--remaining;
		rise *= decay;
		force = decay * force + (1.0 - decay) * rise;
		return force;
	}
}
