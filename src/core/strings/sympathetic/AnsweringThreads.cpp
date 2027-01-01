// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/strings/sympathetic/AnsweringThreads.h"
#include <algorithm>
#include "core/bodies/ResonatorBank.h"

namespace instrument
{
	namespace
	{
		constexpr double LOOSE = 1e-3; // N/m, a spring that holds nothing any more
	}

	void AnsweringThreads::reset() { *this = {}; }

	void AnsweringThreads::configure(const CouplingMatrix &coupling, const ResonatorBank (&bodies)[NUM_MODULES], const bool (&played)[NUM_MODULES],
		const bool (&silenced)[NUM_MODULES], AnsweringBodies &others)
	{
		tied = false;
		std::fill_n(calls, NUM_MODULES, false);
		for (int a = 0; a < NUM_MODULES; ++a)
			for (int b = 0; b < NUM_MODULES; ++b)
			{
				const double strength = a != b && played[a] && !played[b] && !silenced[b] ? coupling.strength[a][b] * coupling.transmission[a][b] : 0.0;
				calls[b] |= strength > 0.0;
				wanted[a][b] = strength * SYMPATHY_STIFFNESS_RATIO * std::min(bodies[a].fundamentalStiffness(), others.stiffness[b]);
				tied |= wanted[a][b] != 0.0 || stiffness[a][b] != 0.0;
			}
	}

	void AnsweringThreads::exchange(const ResonatorBank (&bodies)[NUM_MODULES], const double (&holds)[NUM_MODULES], AnsweringBodies &others, double (&forces)[NUM_MODULES])
	{
		for (int b = 0; b < NUM_MODULES; ++b)
			others.called[b] |= calls[b];
		if (!tied)
			return;
		for (int a = 0; a < NUM_MODULES; ++a)
		{
			double moves = 0.0;
			bool read = false;
			for (int b = 0; b < NUM_MODULES; ++b)
			{
				double &now = stiffness[a][b];
				const double to = wanted[a][b];
				if (now == 0.0 && to == 0.0)
					continue;
				now += PICKUP_SMOOTHING * (to - now);
				if (to == 0.0 && now < LOOSE)
					now = 0.0;
				if (!read)
				{
					moves = bodies[a].couplingDisplacement();
					read = true;
				}
				// Many notes on one body: together they hold it no more than ANSWERING_HOLD threads would, or it would no longer be free to ring.
				const double most = ANSWERING_HOLD * SYMPATHY_STIFFNESS_RATIO * others.stiffness[b];
				const double spring = now * holds[a] * (1.0 - others.gone[b]) * std::min(1.0, most / std::max(others.held[b], most));
				const double force = spring * (others.moves[b] - moves);
				forces[a] += force;
				others.push[b] -= force;
				others.holding[b] += now * holds[a];
			}
		}
	}
}
