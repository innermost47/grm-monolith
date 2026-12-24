// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// What a rule of the dice is worth at rest, as they were always thrown, and at their most intense (IntensityLaw).
	struct IntensitySpan
	{
		double calm, usual, full;
	};
}
