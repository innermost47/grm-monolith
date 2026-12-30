// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/bodies/topologies/BellTopology.h"
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"
#include "core/drums/JingleCluster.h"
#include "core/bodies/topologies/PlateMechanics.h"

namespace instrument
{
	namespace
	{
		// Lowest mode (2 nodal diameters) of a free circular plate, lambda^2 = 5.253 for nu = 0.33
		// (Leissa, Vibration of Plates, NASA SP-160, 1969, table 2.4).
		constexpr double LAMBDA2_20 = 5.253;
		// Chladni's law for flat plates: f_mn proportional to (m + 2n)^2 (Rossing, "Chladni's law for vibrating
		// plates", Am. J. Phys. 50, 1982), m nodal diameters, n nodal circles.
		constexpr int MAX_DIAMETERS = 10;
		constexpr int MAX_CIRCLES = 3;
		// Partials of a tuned minor-third church bell relative to the prime (hum, prime, tierce, quint, nominal,
		// deciem, undeciem, duodeciem, double octave): Rossing & Perrin, "Vibrations of bells", Applied Acoustics 20,
		// 1987; Fletcher & Rossing §21.
		constexpr double BELL_PARTIALS[] = {0.5, 1.0, 1.2, 1.5, 2.0, 2.5, 2.667, 3.0, 4.0};
		constexpr int BELL_PARTIAL_COUNT = 9;
	}

	// f_20 = lambda^2 / (2 pi a^2) sqrt(D / rho h), a = diameter / 2
	double BellTopology::fundamental(const BodyModuleParams &p) const
	{
		const double radius = 0.5 * p.size;
		return LAMBDA2_20 * PlateMechanics::flexuralFactor(p) / (2.0 * PI * radius * radius);
	}

	double BellTopology::impedance(const BodyModuleParams &p) const
	{
		return PlateMechanics::pointImpedance(p);
	}

	double BellTopology::computeModes(const BodyModuleParams &p, double f0, ModeBuffer &modes) const
	{
		const double radius = std::sqrt(LAMBDA2_20 * PlateMechanics::flexuralFactor(p) / (2.0 * PI * f0));
		const double mass = p.density * p.thickness * PI * radius * radius;
		if (const auto *set = JingleCluster::of(p.jingles))
		{
			JingleCluster::write(*set, f0, modes);
			return mass;
		}
		// Flat-plate ratios to the (2,0) mode, in increasing order.
		ModeBuffer flat;
		for (int n = 0; n <= MAX_CIRCLES; ++n)
		{
			for (int m = (n == 0 ? 2 : 0); m <= MAX_DIAMETERS; ++m)
			{
				const double ratio = (m + 2.0 * n) * (m + 2.0 * n) / 4.0;
				const double atE = SQRT2 * std::cos(m * PI * p.pos);
				const double atP = SQRT2 * std::cos(m * PI * p.pickup);
				flat.push({ratio, atE, atP, 0.0});
			}
		}
		std::sort(flat.begin(), flat.end(), [](const RawMode &a, const RawMode &b)
				  { return a.f < b.f; });

		// The note sounds the prime (second bell partial); the flat plate sounds its lowest mode.
		const double bellScale = BELL_PARTIALS[BELL_PARTIAL_COUNT - 1] / flat.items[BELL_PARTIAL_COUNT - 1].f;
		int index = 0;
		for (const auto &mode : flat)
		{
			const double flatRatio = mode.f;
			const double bellRatio = index < BELL_PARTIAL_COUNT ? BELL_PARTIALS[index] : mode.f * bellScale;
			const double ratio = std::exp((1.0 - p.shape) * std::log(flatRatio) + p.shape * std::log(bellRatio));
			modes.push({f0 * ratio, mode.at_e, mode.at_p, 0.0});
			++index;
		}

		return mass;
	}

	// Bells of similar profiles: diameter and wall both ~ 1/f.
	ScalingLaw BellTopology::scaling() const
	{
		ScalingLaw law;
		law.size = DimensionScaling::scaled(SCALING_BELL_EXPONENT, SCALING_BELL_SPREAD);
		law.thickness = DimensionScaling::scaled(SCALING_BELL_EXPONENT, SCALING_BELL_SPREAD);
		return law;
	}
}
