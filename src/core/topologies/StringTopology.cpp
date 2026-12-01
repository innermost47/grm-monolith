// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/topologies/StringTopology.h"
#include <cmath>
#include "core/CoreConstants.hpp"

namespace instrument
{
	double StringTopology::computeModes(const BodyModuleParams &p, double noteFreq, double effectiveScale, ModeBuffer &modes) const
	{
		double r = p.thickness, T = p.tension;
		double mu = p.density * PI * r * r, c = std::sqrt(T / mu);
		double L = (c / (2.0 * noteFreq)) * effectiveScale;

		for (int n = 1; n <= MODES_PER_MODULE; ++n)
		{
			double f = (n * c / (2.0 * L)) * (1.0 + p.shape_z * 0.05 * n + 0.02 * p.shape_x - 0.02 * p.shape_y);
			modes.push({f, SQRT2 * std::sin(n * PI * (p.pos + 0.03 * p.shape_x)), SQRT2 * std::sin(n * PI * (p.pickup + 0.03 * p.shape_y))});
		}
		return mu * L;
	}
}
