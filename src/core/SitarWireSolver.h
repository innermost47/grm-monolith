// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/SteelWire.hpp"

namespace instrument
{
	class SitarWireSolver
	{
	public:
		static constexpr int FULL_SCALE = -1;
		// sizeAt selects the reference pitch for locating the stop independently of retuning.
		static SteelWire solve(int note, double gaugeMm, int sizeAt);
	};
}
