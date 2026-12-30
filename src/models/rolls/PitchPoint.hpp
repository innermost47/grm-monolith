// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// One point of a line of pitch, as a hand draws it over the keys.
	struct PitchPoint
	{
		double time = 0.0;		// quarter notes from the phrase's start
		double semitones = 0.0; // 60.0 is the middle of the row of C4
	};
}
