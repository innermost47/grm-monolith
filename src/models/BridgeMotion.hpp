// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// How a bridge moves when nothing holds it: all together, and bending once if it is hollow.
	struct BridgeMotion
	{
		double mass = 0.0;	  // kg
		double squared = 0.0; // (rad/s)^2 of the bending, 0 for a stiff bridge
		double feet = 0.0, top = 0.0; // kg^(-1/2): how far the bending moves its feet and the strings, for a modal mass of 1 kg
	};
}
