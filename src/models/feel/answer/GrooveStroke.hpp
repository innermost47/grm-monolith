// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// One stroke of a rhythm. Its place is not always on a step: three may share the time of two.
	struct GrooveStroke
	{
		double at = 0.0; // steps from the start of the loop
		int key = 0;
		float velocity = 0.0f;
		double rank = 0.0; // the lower, the sooner it comes as the intensity goes up: 0 is always there, past 1 never
		int roll = 0;	   // the roll it belongs to, 0 for a stroke of its own
		bool start = false; // that roll can be taken up there
	};
}
