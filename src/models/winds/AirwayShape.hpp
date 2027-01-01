// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/winds/AirwayPockets.hpp"

namespace instrument
{
	constexpr int AIRWAY_SECTIONS = 44;

	// An airway cut into short tubes, from the glottis outwards.
	struct AirwayShape
	{
		double step = 0.0;				   // m, length of each tube
		double area[AIRWAY_SECTIONS] = {}; // cm^2, as published
		double folded[AIRWAY_SECTIONS] = {}; // how much longer its edge is than a circle's of that area, 0 for a round pipe
		bool sealed = false; // its far end pressed on something else: the second door is there
		double velum = 0.0; // m from the glottis, where the nose opens
		AirwayPockets pockets;
	};
}
