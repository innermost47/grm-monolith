// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// What one audio block cost (LoadTrace). Times in seconds.
	struct BlockLoad
	{
		double at = 0.0;	  // since the trace began
		double lasts = 0.0;	  // of sound
		double took = 0.0;	  // to compute
		double gap = 0.0;	  // since the previous block began, 0 for the first one
		double running = 1.0; // share of `took` the processor gave to this thread; the rest went to others
		int notes = 0;
		int together = 1; // instances computing at that moment, this one included
		bool newModel = false;
	};
}
