// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// A string as it lies on its instrument, seen from the front with the neck up. SI units.
	struct LaidString
	{
		double hz = 0.0;	   // when it sounds whole
		double length = 0.0;   // from its bridge to its far end; 0 when there is no such string
		double diameter = 0.0; // as it looks, winding included
		int metal = 0;		   // MaterialId of what is seen of it
		float over = 0.0f;	   // where it crosses its bridge, from the left end (-1) to the right one (1)
		float end = 0.0f;	   // the same across the neck, at its far end
		float stands = 0.0f;   // where a bridge of its own stands, from the far end (0) to the tail (1); 0 when they share one
	};
}
