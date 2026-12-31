// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/bodies/ModuleGeom.hpp"
#include "models/winds/ReedDesign.hpp"

namespace instrument
{
	// A reed instrument as the list offers it: what its knobs are set to when it is chosen.
	struct ReedSpec
	{
		const char *name = "";
		int geom = GEOM_CLOSED_TUBE;
		int lowest = 50;	  // MIDI note with every hole closed
		double bore = 0.0073; // m, radius, of the wide end of a cone
		double throat = 0.0;  // m, radius where the reed sits on a cone
		ReedDesign reed;
	};
}
