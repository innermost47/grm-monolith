// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/bodies/ModuleGeom.hpp"
#include "models/winds/JetDesign.hpp"

namespace instrument
{
	// A flute as the list offers it: what its knobs are set to when it is chosen.
	struct FluteSpec
	{
		const char *name = "";
		int geom = GEOM_OPEN_TUBE;
		int lowest = 60;	  // MIDI note with every hole closed
		double bore = 0.0095; // m, radius at the lowest note
		JetDesign jet;
	};
}
