// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Something the musician did while a phrase was recording, stamped with its place in the phrase.
	struct PhraseTouch
	{
		int target = 0;		   // the knob (LfoTarget), or NOTE_LANE
		double position = 0.0; // quarter notes in the phrase
		double song = 0.0;	   // quarter notes since the phrase started, loops included
		float value = 0.0f;	   // the knob in its own units, or the velocity (0: the key is released)
		int note = 0;
		int track = 0;
	};
}
