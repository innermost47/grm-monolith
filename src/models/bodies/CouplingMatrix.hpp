// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	// Sympathetic coupling between every pair of modules (symmetric, zero diagonal).
	struct CouplingMatrix
	{
		double strength[NUM_MODULES][NUM_MODULES] = {};		// user setting, 0..1
		double transmission[NUM_MODULES][NUM_MODULES] = {}; // impedance transmission 4 Za Zb / (Za + Zb)^2, from the GRM

		// These modules (one bit each), and all that a chain of threads ties to them.
		unsigned tiedTo(unsigned modules) const
		{
			for (unsigned found = modules;; modules = found)
			{
				for (int a = 0; a < NUM_MODULES; ++a)
					for (int b = 0; b < NUM_MODULES; ++b)
						if ((modules >> a & 1u) != 0 && strength[a][b] > 0.0)
							found |= 1u << b;
				if (found == modules)
					return found;
			}
		}
	};
}
