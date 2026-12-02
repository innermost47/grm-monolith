// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// The snare unit of a module: a snare-side head carrying the wires, driven by the module's body through the
	// air of the shell. Its own settings, independent of the body that drives it (see SnareBed).
	struct SnareParams
	{
		double strainer = 0.0;	   // 0 wires off, else strainer tension 0..1 (strand tension and preload)
		double headTension = 0.0;  // N/m, snare-side head
		double coupling = 0.0;	   // 0..1, how much of the shell's air spring joins the body to the head
		int strands = 0;		   // number of strands in the set
		double level = 0.0;		   // 0..1, the unit's share of the module's output
	};
}
