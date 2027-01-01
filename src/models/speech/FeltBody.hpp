// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// What a feeling does to the body of whoever sings, against the same one in a plain mood.
	struct FeltBody
	{
		double effort = 0.0;  // of what is left above the breath of the note, how much more they push
		double breath = 1.0;  // times that breath
		double gap = 1.0;	  // times what is left behind the folds
		double leak = 0.0;	  // m^2, of the cartilages, on top of their own
		double unlike = 0.0;  // how much tighter one fold is than the other
		double rim = 0.0;	  // Hz, of the rim of the tube above the folds, 0 when it stands apart
		double rimmed = 0.0;  // m, half of what is left there
		double jaw = 0.0;	  // of its travel, further open
		double larynx = 0.0;  // of its travel, higher
		double vibrato = 1.0; // times their own
	};
}
