// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/bodies/topologies/PlateTopology.h"
#include <cmath>
#include "core/engine/CoreConstants.hpp"
#include "core/bodies/topologies/PlateMechanics.h"

namespace instrument
{
	namespace
	{
		constexpr double MAX_ASPECT_EXTRA = 2.0; // aspect b/a from 1 to 3
		constexpr int MAX_INDEX = 8;			 // modes (m, n) with m, n in 1..8
		// Second coordinate of the strike and listening points, off the symmetry lines of the plate.
		constexpr double STRIKE_Y = 0.37;
		constexpr double PICKUP_Y = 0.61;
	}

	double PlateTopology::aspect(const BodyModuleParams &p)
	{
		return 1.0 + MAX_ASPECT_EXTRA * p.shape;
	}

	// f_mn = (pi / 2) sqrt(D / rho h) (m^2 / a^2 + n^2 / b^2)  (Leissa, Vibration of Plates, NASA SP-160, 1969)
	double PlateTopology::fundamental(const BodyModuleParams &p) const
	{
		const double r = aspect(p);
		return 0.5 * PI * PlateMechanics::flexuralFactor(p) * (1.0 + 1.0 / (r * r)) / (p.size * p.size);
	}

	double PlateTopology::impedance(const BodyModuleParams &p) const
	{
		return PlateMechanics::pointImpedance(p);
	}

	double PlateTopology::computeModes(const BodyModuleParams &p, double f0, ModeBuffer &modes) const
	{
		const double r = aspect(p);
		const double kappa = PlateMechanics::flexuralFactor(p);
		const double width = std::sqrt(0.5 * PI * kappa * (1.0 + 1.0 / (r * r)) / f0);
		const double unit = 0.5 * PI * kappa / (width * width);

		for (int m = 1; m <= MAX_INDEX; ++m)
		{
			for (int n = 1; n <= MAX_INDEX; ++n)
			{
				const double f = unit * (m * m + n * n / (r * r));
				const double atE = 2.0 * std::sin(m * PI * p.pos) * std::sin(n * PI * STRIKE_Y);
				const double atP = 2.0 * std::sin(m * PI * p.pickup) * std::sin(n * PI * PICKUP_Y);
				modes.push({f, atE, atP, 0.0});
			}
		}
		return p.density * p.thickness * width * width * r;
	}
}
