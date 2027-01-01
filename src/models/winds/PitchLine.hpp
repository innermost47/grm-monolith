// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// The line a singer draws from note to note.
	struct PitchLine
	{
		bool drawn = false; // by muscles that have a weight; otherwise the pitch leaps and trails, as that of a section
		double slide = 0.1; // 0 to 1, from as fast as a voice can go to a long portamento
		double scoop = 20.0; // cents, how far under its note a firm voice begins; a soft one begins nearer
		double vibrato = 30.0; // cents
		bool operator==(const PitchLine &o) const { return drawn == o.drawn && slide == o.slide && scoop == o.scoop && vibrato == o.vibrato; }
	};
}
