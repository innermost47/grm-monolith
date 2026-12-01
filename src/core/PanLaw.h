// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Constant-power (sin/cos) stereo pan law.
	class PanLaw
	{
	public:
		// pan in [-1, 1] (clamped), -1 = hard left.
		static void gains(double pan, double &left, double &right);
	};
}
