// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/sequencer/StepTouch.hpp"

namespace instrument
{
	// A written stroke as its track asks for it.
	struct HandedStroke
	{
		int key = 0;
		float velocity = 0.0f;
		StepTouch touch;
		bool locked = false;
		bool chord = false; // the notes of its roll ring together: each has its own voice
		double lean = 0.0;	// what the rhythm of the others does to it, in odds of effort (FeelMirror)
	};
}
