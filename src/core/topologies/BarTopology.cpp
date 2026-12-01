// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/topologies/BarTopology.h"
#include <cmath>
#include "core/CoreConstants.hpp"

namespace instrument
{
	double BarTopology::modeShape(int n, double beta, double x)
	{
		double s = (n % 2 == 1) ? 1.0 : -1.0;
		return std::cos(beta * x) - std::sin(beta * x) + std::exp(-beta * x) + s * std::exp(-beta * (1.0 - x));
	}

	double BarTopology::computeModes(const BodyModuleParams &p, double noteFreq, double effectiveScale, ModeBuffer &modes) const
	{
		static const double BETA[4] = {4.73, 7.85, 11.0, 14.14};
		double K = std::sqrt(p.young * p.thickness * p.thickness / (12.0 * p.density));
		double L = std::sqrt(BETA[0] * BETA[0] * K / (2.0 * PI * noteFreq));

		for (int n = 1; n <= MODES_PER_MODULE; ++n)
		{
			double beta = n <= 4 ? BETA[n - 1] : (2 * n + 1) * PI / 2.0;
			double arch = (n == 2) ? (1.0 - 0.25 * p.shape_z + 0.1 * p.shape_x) : (1.0 + 0.05 * p.shape_y);
			double f = (beta * beta * K / (2.0 * PI * L * L)) * arch;
			modes.push({f, modeShape(n, beta, p.pos + 0.05 * p.shape_x), modeShape(n, beta, p.pickup + 0.05 * p.shape_y)});
		}
		return p.density * p.thickness * p.thickness * 1.5 * L * effectiveScale;
	}
}
