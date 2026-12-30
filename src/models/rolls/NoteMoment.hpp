// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// What a note does at one moment.
	struct NoteMoment
	{
		float drive = 1.0f;		// 0 to 1: how hard it is played, its velocity and the force together
		float hardness = 0.0f;	// 0 to 1: of what strikes it
		float semitones = 0.0f; // from its key
		float level = 1.0f;		// 0 to 1: 1 at full amplitude, 0 once it is 40 dB below
	};
}
