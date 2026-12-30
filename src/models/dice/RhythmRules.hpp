// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/dice/IntensitySpan.hpp"

namespace instrument
{
	// How a rhythm is drawn: that of a melody, or that of a drum.
	struct RhythmRules
	{
		static constexpr int LEVELS = 4; // the bar, a beat, half of it, the rest
		IntensitySpan chance[LEVELS];	 // of a note, by the strength of its place
		IntensitySpan fewest, most;		 // of the steps, when they are spread evenly
		IntensitySpan kept;				 // of the question, in its answer
		IntensitySpan heed;				 // of what the others play: 1 leaves them their room, 0 plays through
	};
}
