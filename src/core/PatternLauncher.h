// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/CoreConstants.hpp"

namespace instrument
{
	// The patterns' MIDI mode (as GRM Hand Pan): a held key asks for its pattern from the next bar line, the last
	// one pressed first; let go, the pattern it plays stops at once. Audio thread only, never allocates.
	class PatternLauncher
	{
	public:
		void reset();
		void press(int pattern);
		// Returns true when the key let go was the playing pattern's: its notes must stop now.
		bool release(int pattern);
		// At a bar line the last pressed key still held becomes the playing pattern (-1: none); returns it.
		int atBarLine();
		int playing() const { return current; }
		// The pattern the next bar line would start: the last pressed key still held (-1: none).
		int next() const { return heldCount > 0 ? held[heldCount - 1] : -1; }

	private:
		int held[SEQ_PATTERNS] = {}; // the held keys' patterns, in the order they were pressed
		int heldCount = 0;
		int current = -1;

		void forget(int pattern);
	};
}
