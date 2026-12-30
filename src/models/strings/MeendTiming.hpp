// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	struct MeendTiming
	{
		double up = 0.0, down = 0.0; // squared duration per metre and second of keyboard spacing
		double manual = 0.0; // seconds, zero for automatic
		double cubic = 0.0, quartic = 0.0, quintic = 0.0; // magnitudes, alternating signs
	};
}
