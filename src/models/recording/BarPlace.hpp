// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Where the music stands when a block begins.
	struct BarPlace
	{
		bool playing = false;
		double bpm = 0.0, barQuarters = 4.0;
		double inside = 0.0; // quarters since a bar began
	};
}
