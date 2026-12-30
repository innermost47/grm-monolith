// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/bodies/topologies/BarTopology.h"
#include <cmath>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	namespace
	{
		// beta_n L of a free-free beam (Fletcher & Rossing, The Physics of Musical Instruments, 2nd ed., §2.15);
		// beyond the table beta_n L -> (2n + 1) pi / 2.
		constexpr double BETA[] = {4.7300, 7.8532, 10.9956, 14.1372, 17.2788};
		constexpr int BETA_COUNT = 5;
		// Exact mode shapes up to this index; above it the asymptotic form avoids cosh/sinh cancellation.
		constexpr int EXACT_SHAPES = 4;
		// Undercut bars tune their first overtones to 4x and 10x the fundamental (marimba; Bork, "Practical tuning
		// of xylophone bars and resonators", Applied Acoustics 46, 1995; Fletcher & Rossing §19.3).
		constexpr double TUNED_RATIO[] = {1.0, 4.0, 10.0};
		constexpr int TUNED_COUNT = 3;
		// Bar width over thickness of a concert marimba bar (about 5 cm by 2 cm).
		constexpr double WIDTH_TO_THICKNESS = 2.5;
	}

	double BarTopology::beta(int n)
	{
		return n <= BETA_COUNT ? BETA[n - 1] : (2.0 * n + 1.0) * PI / 2.0;
	}

	// Normalised free-free shape (value 2 at the free ends, mean square 1).
	double BarTopology::modeShape(int n, double x)
	{
		const double b = beta(n);
		if (n <= EXACT_SHAPES)
		{
			const double sigma = (std::cosh(b) - std::cos(b)) / (std::sinh(b) - std::sin(b));
			return std::cosh(b * x) + std::cos(b * x) - sigma * (std::sinh(b * x) + std::sin(b * x));
		}
		const double s = (n % 2 == 1) ? 1.0 : -1.0;
		return std::cos(b * x) - std::sin(b * x) + std::exp(-b * x) + s * std::exp(-b * (1.0 - x));
	}

	// K c_L with K = h / sqrt(12) (radius of gyration) and c_L = sqrt(E / rho).
	double BarTopology::bendingFactor(const BodyModuleParams &p)
	{
		return p.thickness / std::sqrt(12.0) * std::sqrt(p.young / p.density);
	}

	// f_1 = beta_1^2 K c_L / (2 pi L^2)
	double BarTopology::fundamental(const BodyModuleParams &p) const
	{
		return beta(1) * beta(1) * bendingFactor(p) / (2.0 * PI * p.size * p.size);
	}

	// Characteristic impedance rho c_L A of the bar's cross-section.
	double BarTopology::impedance(const BodyModuleParams &p) const
	{
		return std::sqrt(p.young * p.density) * WIDTH_TO_THICKNESS * p.thickness * p.thickness;
	}

	double BarTopology::computeModes(const BodyModuleParams &p, double f0, ModeBuffer &modes) const
	{
		const double length = std::sqrt(beta(1) * beta(1) * bendingFactor(p) / (2.0 * PI * f0));
		auto freeRatio = [](int n)
		{ return (beta(n) / beta(1)) * (beta(n) / beta(1)); };
		// The undercut raises the higher modes with the last tuned one, keeping their order.
		const double upperShift = std::pow(TUNED_RATIO[TUNED_COUNT - 1] / freeRatio(TUNED_COUNT), p.shape);
		for (int n = 1; n <= MODES_PER_MODULE; ++n)
		{
			double ratio = freeRatio(n);
			if (n <= TUNED_COUNT)
				ratio = std::exp((1.0 - p.shape) * std::log(ratio) + p.shape * std::log(TUNED_RATIO[n - 1]));
			else
				ratio *= upperShift;
			modes.push({f0 * ratio, modeShape(n, p.pos), modeShape(n, p.pickup), 0.0});
		}
		return p.density * p.thickness * WIDTH_TO_THICKNESS * p.thickness * length;
	}

	// Measured marimbas and xylophones: length and thickness both follow the family, the network reconciles them
	// with the uniform bar's law (real bars are undercut).
	ScalingLaw BarTopology::scaling() const
	{
		ScalingLaw law;
		law.size = DimensionScaling::scaled(SCALING_BAR_SIZE_EXPONENT, SCALING_BAR_SIZE_SPREAD);
		law.thickness = DimensionScaling::scaled(SCALING_BAR_THICKNESS_EXPONENT, SCALING_BAR_THICKNESS_SPREAD);
		return law;
	}
}
