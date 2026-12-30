// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/exciters/FeltHammer.h"
#include <algorithm>
#include <cmath>
#include "core/piano/HammerConstants.hpp"
#include "core/piano/PianoConstants.hpp"

namespace instrument
{
	void FeltHammer::strike(const HammerSpec &felt, int strings, double speed, double sampleRate)
	{
		spec = felt;
		velocity = speed;
		first = active = speed > 0.0 && spec.mass > 0.0 && spec.relaxation > 0.0;
		if (!active)
			return;
		port = 1.0 / std::sqrt(static_cast<double>(strings));
		dt = 1.0 / sampleRate;
		compression = previousPower = memory = 0.0;
		pole = std::exp(-dt / spec.relaxation);
		rampWeight = (1.0 - pole) * spec.relaxation / dt;
	}

	double FeltHammer::law(double depth) const
	{
		return spec.growth > 0.0 ? std::expm1(spec.growth * depth) : std::pow(depth, spec.exponent);
	}

	double FeltHammer::next(const DrivePoint &point)
	{
		if (!active)
			return 0.0;
		if (first)
		{
			position = port * point.displacement;
			first = false;
		}
		velocity -= (hammer::GRAVITY + spec.lift) * dt;
		const double freePosition = position + dt * velocity;
		const double surface = port * (point.displacement + dt * point.freeVelocity);
		const double freeDepth = (freePosition - surface) / piano::MILLI;
		const double compliance = dt * (dt / spec.mass + port * port * point.admittance) / piano::MILLI;

		// Exact exponential memory for piecewise linear compression^p. The
		// relaxation time is shorter than one typical host sample.
		const double history = pole * memory + (rampWeight - pole) * previousPower;
		const double slope = 1.0 - spec.memory * (1.0 - rampWeight);
		const double offset = spec.memory * history;
		double force = 0.0;
		compression = std::max(0.0, freeDepth);
		previousPower = law(compression);
		if (slope * previousPower > offset)
		{
			// Eliminate hammer and string acceleration. The remaining relation
			// x + compliance F(x) = freeDepth is strictly increasing on contact.
			double lo = 0.0, hi = freeDepth;
			for (int i = 0; i < hammer::BISECTION_STEPS; ++i)
			{
				compression = 0.5 * (lo + hi);
				previousPower = law(compression);
				force = spec.stiffness * std::max(0.0, slope * previousPower - offset);
				if (compression + compliance * force > freeDepth)
					hi = compression;
				else
					lo = compression;
			}
		}
		memory = history + (1.0 - rampWeight) * previousPower;
		velocity -= dt * force / spec.mass;
		position += dt * velocity;
		if (position <= -hammer::CHECK_DISTANCE && velocity < 0.0)
			stop();
		return port * force;
	}
}
