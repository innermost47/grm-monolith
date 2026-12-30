// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// What the sound costs the computer: the share of the time a block lasts, and how many blocks came too late.
	struct LoadReading
	{
		double share = 0.0;
		int late = 0;
	};
}
