// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Something that happens on a held note, for as long as the curve of its knob is up: a toot, a call, a shut mouth.
	struct PhraseEvent
	{
		int target = 0; // LfoTarget
		double from = 0.0, to = 0.0; // quarter notes
	};
}
