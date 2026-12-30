// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/bodies/topologies/StringTopology.h"
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"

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
	double StringTopology::bendingForce(double young, double diameter, double length)
	{
		const double d2 = diameter * diameter;
		return PI * PI * PI * young * d2 * d2 / (64.0 * length * length);
	}

	double StringTopology::modalProperties(const BodyModuleParams &p, double f0, double &dispersion)
	{
		const double mu = linearDensity(p);
		const double c = std::sqrt(p.tension / mu);
		const double length = c / (2.0 * f0);
		dispersion = bendingForce(p.young, p.thickness, length) / p.tension * p.piano.dispersionRatio;
		return mu * length * p.piano.massRatio;
	}

	double StringTopology::partial(double f0, double dispersion, int harmonic)
	{
		return harmonic * f0 * std::sqrt((1.0 + dispersion * harmonic * harmonic) / (1.0 + dispersion));
	}

	double StringTopology::shape(int harmonic, double position, double scale)
	{
		return scale * std::sin(harmonic * PI * position);
	}

	double StringTopology::contactShape(int harmonic, double position, double width, double scale)
	{
		const double angle = harmonic * PI * std::min({0.5 * width, position, 1.0 - position});
		return shape(harmonic, position, scale) * (angle > 0.0 ? std::sin(angle) / angle : 1.0);
	}

	double StringTopology::computeModes(const BodyModuleParams &p, double f0, ModeBuffer &modes) const
	{
		double b;
		const double mass = modalProperties(p, f0, b);
		f0 *= p.piano.stretch;

		const bool piano = p.piano.decay > 0.0;
		// Average the mode over a uniform contact, clipped at a support.
		const double width = p.pick.width > 0.0 ? p.pick.width * linearDensity(p) / mass : p.piano.hammer.widthFraction;
		const int limit = piano ? PIANO_MODE_CAPACITY : modes.stringLimit;
		for (int n = 1; n <= limit; ++n)
		{
			const double f = partial(f0, b, n);
			if (f >= modes.upperHz)
				break;
			// Fade the extra modes in with the profile. Both ports share the weight.
			const double scale = piano && n > MODES_PER_MODULE ? SQRT2 * std::sqrt(p.shape) : SQRT2;
			const double decay = p.piano.decay + p.piano.quadraticDecay * n * n;
			modes.push({f, contactShape(n, p.pos, width, scale), shape(n, p.pickup, scale), decay});
		}
		return mass;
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
