// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/feel/FeelConstants.hpp"

namespace instrument
{
	// What is expected of a source before it is known, and what of its habits counts.
	struct FeelHabits
	{
		double usual, mass; // an effort, and how many strokes that opinion is worth
		double share;		// of its habits, against that opinion
		double pace;		// what being busy adds, 0 when only the nuance counts
		double phrase;		// how long a stroke is remembered, in seconds
		double indifference; // moves smaller than this say nothing
		double given = 1.0;	 // what brings the odds of its sound to those of the hand
		double lenient = 0.0; // who always plays softly is no softer than usual: how many strokes hold the opinion that he does not
		double faintest = feel::FAINTEST;
	};
}
