// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/winds/PipeMembrane.h"
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"
#include "core/winds/FluteConstants.hpp"

namespace instrument
{
	void PipeMembrane::tune(double radius, double frequency, double loud, double sampleRate)
	{
		dt = 1.0 / sampleRate;
		inertia = flutes::MEMBRANE_MASS / (dt * dt);
		resistance = flutes::MEMBRANE_RESISTANCE / (2.0 * dt);
		// The centred scheme below then resonates exactly at the film's frequency.
		stiffness = 2.0 * inertia * (1.0 - std::cos(2.0 * PI * std::min(flutes::MEMBRANE_HZ * dt, 0.45)));
		constexpr double AREA = PI * flutes::MEMBRANE_RADIUS * flutes::MEMBRANE_RADIUS;
		const double pascals = flutes::LOUD_PRESSURE / (flutes::LOUD_SWING * loud);
		push = AREA * pascals;
		radiated = AREA / (PI * radius * radius) * AIR_DENSITY * SPEED_OF_SOUND / pascals / (2.0 * PI * frequency);
	}

	double PipeMembrane::tick(double air)
	{
		// The stretch acts on the mean of the past and the coming step: stable however hard the film is pushed.
		const double stretch = 0.5 * flutes::MEMBRANE_STRETCH * x * x;
		const double next = (push * air + (2.0 * inertia - stiffness) * x - (inertia - resistance + stretch) * previous) /
			(inertia + resistance + stretch);
		const double acceleration = (next - 2.0 * x + previous) / (dt * dt);
		previous = x;
		x = next;
		// A source this small is heard by its acceleration: the higher, the louder. The bank counts the air entering
		// the pipe, the film gives it out.
		return -radiated * acceleration;
	}
}
