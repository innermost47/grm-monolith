// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/piano/SteelWire.hpp"
#include "models/piano/WireScale.hpp"

namespace instrument
{
	// An open string beside those of the melody: rhythm or sympathy.
	class FreeWireSolver
	{
	public:
		static constexpr int FULL_SCALE = -1;
		// sizeAt selects the reference pitch for locating the stop independently of retuning.
		static SteelWire solve(const WireScale &scale, int note, double gaugeMm, int sizeAt);
	};
}
