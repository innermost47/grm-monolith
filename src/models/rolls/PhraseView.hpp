// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"
#include "models/gestures/LfoTarget.hpp"

namespace instrument
{
	// How the editor looks at a phrase, kept for each track so that reopening it finds the same framing.
	struct PhraseView
	{
		int lane = LfoNone; // the notes, or a knob
		double start = 0.0, end = PHRASE_DEFAULT_QUARTERS;
		double selectionStart = 0.0, selectionEnd = 0.0;
		double low = 0.0, high = 0.0; // semitones in sight, the same twice before it was ever shown

		float rowHeight = 0.0f; // requested pixels per semitone, independent of the curve rack

		bool hasSelection() const { return selectionEnd > selectionStart; }
	};
}
