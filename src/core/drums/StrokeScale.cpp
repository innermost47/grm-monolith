// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/drums/StrokeScale.h"
#include <cmath>

namespace instrument
{
	void StrokeScale::setDecay(double perSecond, double dt) { keep = std::exp(-2.0 * perSecond * dt); }

	double StrokeScale::follow(double force, double gain)
	{
		const double energy = force / gain * (force / gain);
		real = STILL + keep * (real - STILL) + energy;
		heard = STILL + keep * (heard - STILL) + gain * gain * energy;
		return std::sqrt(heard / real);
	}
}
