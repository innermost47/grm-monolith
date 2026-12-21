// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Solved crossings per second. Equal endpoints select manual timing.
	struct SweepRates
	{
		double fast = 0.0, slow = 0.0;
		double speed(double velocity) const { return slow + velocity * (fast - slow); }
	};
}
