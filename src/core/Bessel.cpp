// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/Bessel.h"
#include <cmath>
#include "core/CoreConstants.hpp"

namespace instrument
{
	double Bessel::firstKind(int order, double x)
	{
		// Trapezoidal rule over [0, pi] with N intervals: half weight at both ends.
		constexpr int n = BESSEL_QUADRATURE_POINTS;
		const double step = PI / n;
		double sum = 0.5 * (1.0 + std::cos(order * PI)); // t = 0 gives cos 0, t = pi gives cos(n pi)
		for (int k = 1; k < n; ++k)
		{
			const double t = k * step;
			sum += std::cos(order * t - x * std::sin(t));
		}
		return sum / n;
	}
}
