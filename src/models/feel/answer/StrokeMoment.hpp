// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// A stroke on its way, as the hands that give it see it.
	struct StrokeMoment
	{
		double quarter = 0.0;	// of the song
		double fromStart = 0.0; // quarters, from the start of its pattern
		double force = 0.0;		// 0 to 1
		int head = 0;			// which of the instruments of the musician
		double landing = 0.0;	// where on it, 0 to 1
	};
}
