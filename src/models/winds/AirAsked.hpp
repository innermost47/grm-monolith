// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// What a note asks of whoever blows it.
	struct AirAsked
	{
		double pressure = 0.0; // Pa
		double flow = 0.0;	   // m^3/s
	};
}
