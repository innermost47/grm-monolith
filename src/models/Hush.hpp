// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// The silence of an accompanist when the one he follows stops dead.
	struct Hush
	{
		double from = 0.0, until = 0.0; // quarters
		double struck = 0.0;			 // seconds: the last stroke before it
		double depth = 0.0;				 // odds: how soft he comes back, then his strength returns
	};
}
