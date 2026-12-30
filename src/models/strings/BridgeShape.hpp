// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/strings/BridgeTop.hpp"

namespace instrument
{
	// The bridge the strings of an instrument stand on: a plate on two feet, or a block glued all along.
	struct BridgeShape
	{
		const char *name;
		double width;	  // m, across the strings
		double foot;	  // m, along the strings
		double feet;	  // m, between the middles of its two feet
		double lean;	  // where the melody string stands: 0 in the middle, 1 over a foot
		bool hollow;	  // nothing under the plate between its feet: it bends there
		double legs;	  // kg, of the feet under the plate
		double density, young, loss; // kg/m^3, Pa, 1/Q
		double thickness; // m, as usually built (BodyDesign)
		BridgeTop top;
	};
}
