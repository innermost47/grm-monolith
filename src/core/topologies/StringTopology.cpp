// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/topologies/StringTopology.h"
#include <cmath>
#include "core/CoreConstants.hpp"

namespace instrument
{
	// mu = rho * pi * d^2 / 4 (solid round string of diameter d = thickness)
	double StringTopology::linearDensity(const BodyModuleParams &p)
	{
		return p.density * PI * p.thickness * p.thickness / 4.0;
	}

	// Ideal string: f1 = c / 2L, c = sqrt(T / mu).
	double StringTopology::fundamental(const BodyModuleParams &p)const
	{
		return std::sqrt(p.tension / linearDensity(p)) / (2.0 * p.size);
	}

	// Characteristic impedance Z = sqrt(T * mu).
	double StringTopology::impedance(const BodyModuleParams &p) const
	{
		return std::sqrt(p.tension * linearDensity(p));
	}

	// Stiff string (Fletcher, "Normal vibration frequencies of a stiff piano string", JASA 36, 1964):
	// f_n = n f_ideal sqrt(1 + B n^2), B = pi^3 E d^4 / (64 T L^2). Normalised so that f_1 = f0 exactly.
	double StringTopology::computeModes(const BodyModuleParams &p, double f0, ModeBuffer &modes) const
	{
		const double mu = linearDensity(p);
		const double c = std::sqrt(p.tension / mu);
		const double length = c / (2.0 * f0);
		const double d2 = p.thickness * p.thickness;
		const double b = PI * PI * PI * p.young * d2 * d2 / (64.0 * p.tension * length * length);

		for (int n = 1; n <= MODES_PER_MODULE; ++n)
		{
			const double f = n * f0 * std::sqrt((1.0 + b * n * n) / (1.0 + b));
			modes.push({f, SQRT2 * std::sin(n * PI * p.pos), SQRT2 * std::sin(n * PI * p.pickup), 0.0});
		}
		return mu * length;
	}

	// A piano: the length follows the scale, the tension stays, the diameter gives what the law asks.
	ScalingLaw StringTopology::scaling() const
	{
		ScalingLaw law;
		law.size = DimensionScaling::scaled(SCALING_STRING_SIZE_EXPONENT, SCALING_STRING_SIZE_SPREAD);
		law.thickness = DimensionScaling::free();
		return law;
	}
}
