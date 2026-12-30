// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/feel/answer/HandedStroke.hpp"
#include "models/sequencer/PatternId.hpp"

namespace instrument
{
	// A stroke that is decided and that a hand has not given yet.
	struct ComingStroke
	{
		double due = 0.0; // quarters of the song
		int module = 0;
		PatternId pattern;
		HandedStroke stroke;
		bool written = false;  // it comes before its place, `ahead` quarters
		double ahead = 0.0;
		double until = 0.0;	   // of an added one: where the hand leaves it
		float share = 1.0f;	   // see LiveStroke
	};
}
