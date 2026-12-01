// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/topologies/TubeTopology.h"
#include <cmath>
#include "core/CoreConstants.hpp"

namespace instrument
{
	double TubeTopology::computeModes(const BodyModuleParams &p, double noteFreq, double effectiveScale, ModeBuffer &modes) const
	{
		for (int n = 1; n <= MODES_PER_MODULE; ++n)
		{
			double f = (n * noteFreq / effectiveScale) * (1.0 + p.shape_z * 0.08 * n + 0.03 * p.shape_x);
			modes.push({f, SQRT2 * std::sin(n * PI * p.pos), SQRT2 * std::sin(n * PI * p.pickup)});
		}
		return 0.01 * effectiveScale;
	}
}
