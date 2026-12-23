// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/CoreConstants.hpp"

namespace instrument
{
	// A held note of a phrase. Overlapping notes ring together, or slide into each other (Phrase::chords); notes with a gap are attacked again.
	struct PhraseNote
	{
		double start = 0.0, length = 1.0; // quarter notes
		int note = 60;
		float velocity = SEQ_DEFAULT_VELOCITY;
		double end() const { return start + length; }
		bool operator==(const PhraseNote &o) const
		{
			return start == o.start && length == o.length && note == o.note && velocity == o.velocity;
		}
	};
}
