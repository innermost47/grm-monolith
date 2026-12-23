// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <bitset>
#include "core/CoreConstants.hpp"
#include "models/PhraseNote.hpp"

namespace instrument
{
	class Engine;
	struct Phrase;

	// The keys a track holds when its notes ring together (Phrase::chords): pressed and lifted as by a hand on the keyboard,
	// so that which of them share a string is said by the module itself (Voicing). Audio thread, never allocates.
	class TrackKeys
	{
	public:
		// The hand of `track` moves on to `position`, from where it was: `turned` when the loop came round or the song moved
		// back. True when a key has moved.
		bool play(int track, const Phrase &phrase, double position, double since, bool turned, Engine &engine);
		// Lets every key go. True when one was down.
		bool lift(int track, Engine &engine);
		bool any() const { return down.any(); }

	private:
		std::array<PhraseNote, MIDI_KEY_COUNT> notes; // that each key holds
		std::bitset<MIDI_KEY_COUNT> down;
	};
}
