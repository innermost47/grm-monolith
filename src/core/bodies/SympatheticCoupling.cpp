// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/bodies/SympatheticCoupling.h"
#include <algorithm>
#include <cmath>

namespace instrument
{
	namespace
	{
		constexpr double THERE = 1e-6, LOOSE = 1e-3; // of a spring, so near what it has to be; N/m, one that holds nothing any more
	}

	void SympatheticCoupling::configure(const CouplingMatrix &coupling, const ResonatorBank (&bodies)[NUM_MODULES], bool struck, unsigned there)
	{
		sliding = false;
		for (int a = 0; a < NUM_MODULES; ++a)
			for (int b = 0; b < NUM_MODULES; ++b)
			{
				const double softer = std::min(bodies[a].fundamentalStiffness(), bodies[b].fundamentalStiffness());
				const bool both = a != b && (there >> a & 1u) != 0 && (there >> b & 1u) != 0;
				wanted[a][b] = !both ? 0.0 : coupling.strength[a][b] * coupling.transmission[a][b] * SYMPATHY_STIFFNESS_RATIO * softer;
				if (struck || !both)
					stiffness[a][b] = wanted[a][b];
				sliding |= stiffness[a][b] != wanted[a][b];
			}
		link();
	}

	void SympatheticCoupling::link()
	{
		connected = false;
		for (int a = 0; a < NUM_MODULES; ++a)
		{
			joined[a] = false;
			for (int b = 0; b < NUM_MODULES; ++b)
				joined[a] |= stiffness[a][b] != 0.0 || wanted[a][b] != 0.0;
			connected |= joined[a];
		}
	}

	void SympatheticCoupling::slide()
	{
		sliding = false;
		for (int a = 0; a < NUM_MODULES; ++a)
			for (int b = 0; b < NUM_MODULES; ++b)
			{
				double &now = stiffness[a][b];
				const double to = wanted[a][b];
				now = std::abs(to - now) <= THERE * std::max(to, now) || (to == 0.0 && now < LOOSE) ? to : now + PICKUP_SMOOTHING * (to - now);
				sliding |= now != to;
			}
		if (!sliding)
			link();
	}

	void SympatheticCoupling::computeForces(const ResonatorBank (&bodies)[NUM_MODULES], const double (&holds)[NUM_MODULES], double (&forces)[NUM_MODULES])
	{
		if (!connected)
		{
			std::fill_n(forces, NUM_MODULES, 0.0);
			return;
		}
		if (sliding)
			slide();
		double y[NUM_MODULES];
		for (int i = 0; i < NUM_MODULES; ++i)
			y[i] = bodies[i].couplingDisplacement();

		for (int i = 0; i < NUM_MODULES; ++i)
		{
			double f = 0.0;
			for (int j = 0; j < NUM_MODULES; ++j)
				f += stiffness[i][j] * holds[i] * holds[j] * (y[j] - y[i]);
			forces[i] = f;
		}
	}
}
