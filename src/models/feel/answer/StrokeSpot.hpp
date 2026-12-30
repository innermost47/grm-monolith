// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// A stroke chance may write: the key that plays it, and where it lands on the head, 0 centre .. 1 rim.
	struct StrokeSpot
	{
		int key = 0;
		double landing = 0.0;
		double ring = 0.0; // seconds until it has lost two thirds of its strength; 0 when nobody knows
	};
}
