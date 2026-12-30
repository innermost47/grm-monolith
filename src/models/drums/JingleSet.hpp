// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/bodies/MaterialId.hpp"

namespace instrument
{
	// Several small bells, rings or discs shaken together, none quite like the next.
	struct JingleSet
	{
		static constexpr int PARTIALS = 5;
		const char *name = "";
		int bells = 1;							 // told apart by the ear; the grains hit them at random
		double contact = 3.0e-5;				 // s, metal on metal: shorter than a seed on a gourd (estimate)
		double spread = 0.0;					 // relative, half-range of their frequencies
		double ratios[PARTIALS] = {1.0};		 // of one bell's partials (0: no more)
		double gains[PARTIALS] = {1.0};
		// The bell as built, on the module's knobs.
		int material = MATERIAL_BRASS;
		double diameter = 0.025, thickness = 0.0005, loss = 0.002, force = 3.0, grains = 0.4;
		bool struck = false; // hung in a drum: they answer each stroke once instead of being shaken
	};
}
