// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/SympatheticCoupling.h"
#include <algorithm>

namespace instrument
{
	void SympatheticCoupling::configure(const CouplingMatrix &coupling, const ResonatorBank (&bodies)[NUM_MODULES])
	{
		connected = false;
		for (int a = 0; a < NUM_MODULES; ++a)
		{
			joined[a] = false;
			for (int b = 0; b < NUM_MODULES; ++b)
			{
				const double softer = std::min(bodies[a].fundamentalStiffness(), bodies[b].fundamentalStiffness());
				stiffness[a][b] = (a == b) ? 0.0 : coupling.strength[a][b] * coupling.transmission[a][b] * SYMPATHY_STIFFNESS_RATIO * softer;
				joined[a] |= stiffness[a][b] != 0.0;
			}
			connected |= joined[a];
		}
	}

	void SympatheticCoupling::computeForces(const ResonatorBank (&bodies)[NUM_MODULES], double (&forces)[NUM_MODULES]) const
	{
		if (!connected)
		{
			std::fill_n(forces, NUM_MODULES, 0.0);
			return;
		}
		double y[NUM_MODULES];
		for (int i = 0; i < NUM_MODULES; ++i)
			y[i] = bodies[i].couplingDisplacement();

		for (int i = 0; i < NUM_MODULES; ++i)
		{
			double f = 0.0;
			for (int j = 0; j < NUM_MODULES; ++j)
				f += stiffness[i][j] * (y[j] - y[i]);
			forces[i] = f;
		}
	}
}
