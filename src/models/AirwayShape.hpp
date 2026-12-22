// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	constexpr int AIRWAY_SECTIONS = 44;

	// An airway cut into short tubes, from the glottis outwards.
	struct AirwayShape
	{
		double step = 0.0;				   // m, length of each tube
		double area[AIRWAY_SECTIONS] = {}; // cm^2, as published
	};
}
