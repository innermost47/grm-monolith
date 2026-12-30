// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Where a musician puts his strokes against the grid, out of his habits of the last bars.
	struct Pocket
	{
		double lag = 0.0;		 // seconds: behind the beat, or ahead of it below 0
		double eighths = 0.0;	 // how much later than halfway the second half of the beat comes, in beats: 1/6 in a shuffle
		double sixteenths = 0.0; // the same, inside each half
		double loose = 1.0;		 // how far from one another his strokes land, against a usual hand
	};
}
