// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Some flesh that the breath may beat against what faces it.
	struct MouthFlutter
	{
		double place = 38.0; // slices, from the folds
		double near = 0.0;	 // how close it is held: 0 away, 1 where it beats
		double hz = 27.0;	 // about how often it beats, in the breath of somebody who sings
		double rest = -1e-3; // m, what it would leave open if nothing stood in its way: less than nothing, it is pressed
		double size = 1.0;	 // against a man's
	};
}
