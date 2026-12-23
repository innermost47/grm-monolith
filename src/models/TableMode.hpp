// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// One way the table moves, for a modal mass of 1 kg.
	struct TableMode
	{
		int rank = 0;		   // among those of the bare table
		double squared = 0.0;  // (rad/s)^2
		double port = 0.0;	   // kg^(-1/2): the bridge moves by this much of it
		double flow = 0.0;	   // m^2 / kg^(1/2): air pushed out, through the sound hole too
		double heard = 0.0;	   // the same, seen from the listener: each point with its own delay
	};
}
