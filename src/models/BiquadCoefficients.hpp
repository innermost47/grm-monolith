// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// (b0 + b1 z^-1 + b2 z^-2) / (1 + a1 z^-1 + a2 z^-2). The default passes the signal unchanged.
	struct BiquadCoefficients
	{
		double b0 = 1.0, b1 = 0.0, b2 = 0.0;
		double a1 = 0.0, a2 = 0.0;
	};
}
