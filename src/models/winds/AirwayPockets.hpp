// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// The two pockets on both sides of the larynx, taken together: funnels that open into the throat and lead nowhere. Cut into short tubes, from
	// the opening down.
	struct AirwayPockets
	{
		static constexpr int PARTS = 4;
		int at = -1;				 // the section of the airway they open into, or none
		double step = 0.0;			 // m, length of each tube
		double reach = 0.0;			 // m, of the air in front of them that moves with theirs
		double opening = 0.0;		 // cm^2
		double area[PARTS] = {};	 // cm^2
		static constexpr int SIDES = 2; // each has walls of its own
		bool open() const { return at >= 0; }
	};
}
