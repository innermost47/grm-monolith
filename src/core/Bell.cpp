// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/Bell.h"
#include <cmath>
#include "core/CoreConstants.hpp"

namespace instrument
{
	void Bell::tune(double radius, double sampleRate)
	{
		gain = AIR_DENSITY * radius * radius / 4.0 * sampleRate; // rho S / 4 pi r, one metre away
		turn = -std::expm1(-SPEED_OF_SOUND / (radius * sampleRate));
	}

	double Bell::radiated(double velocity)
	{
		const double all = gain * (velocity - last);
		last = velocity;
		shadow += turn * (all - shadow); // the part that goes around the bell
		return 2.0 * all - shadow;
	}
}
