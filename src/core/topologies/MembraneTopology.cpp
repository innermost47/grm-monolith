// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/topologies/MembraneTopology.h"
#include <cmath>
#include "core/CoreConstants.hpp"

namespace instrument
{
	double MembraneTopology::computeModes(const BodyModuleParams &p, double noteFreq, double effectiveScale, ModeBuffer &modes) const
	{
		double sigma = p.density * p.thickness;
		double c = std::sqrt(p.tension / sigma);
		double R = (2.4048 * c / (2.0 * PI * noteFreq)) * effectiveScale;

		for (int n = 1; n <= MODES_PER_MODULE; ++n)
		{
			double f = noteFreq * std::sqrt((double)n) * (1.0 + 0.03 * p.shape_x - 0.03 * p.shape_y);
			modes.push({f, std::sin(n * PI * (p.pos + p.shape_z * 0.1)), std::sin(n * PI * (p.pickup + p.shape_z * 0.1))});
		}
		return sigma * PI * R * R;
	}
}
