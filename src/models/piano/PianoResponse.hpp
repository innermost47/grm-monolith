// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/piano/HammerSpec.hpp"

namespace instrument
{
	// Solved response relative to the neutral steel string, before performance modulation.
	struct PianoResponse
	{
		double massRatio = 1.0;
		double dispersionRatio = 1.0;
		double stretch = 1.0;
		double decay = 0.0;
		double quadraticDecay = 0.0;
		double gainRatio = 1.0;
		int strings = 1;
		double halfSpan = 1.0;
		double sharedDecay = 0.0;
		HammerSpec hammer{};
		int key = -1;
		double lengthRatio = 1.0;
		double length = 0.0; // m, of a string that stands on a body
		double peg = 1.0;	 // how far from its note it is tuned, for that body (BridgeTuning)
	};
}
