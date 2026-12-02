// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/CoreConstants.hpp"

namespace instrument
{
	// Sympathetic coupling between every pair of modules (symmetric, zero diagonal).
	struct CouplingMatrix
	{
		double strength[NUM_MODULES][NUM_MODULES] = {};		// user setting, 0..1
		double transmission[NUM_MODULES][NUM_MODULES] = {}; // impedance transmission 4 Za Zb / (Za + Zb)^2, from the GRM
	};
}
