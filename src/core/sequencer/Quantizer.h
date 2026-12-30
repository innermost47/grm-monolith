// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/rolls/Phrase.hpp"

namespace instrument
{
	// Brings the notes of a phrase to its grid (Phrase::quantize), and gives back what was played: every note keeps it. What a
	// hand has placed stays where it is. arrange() the phrase after.
	class Quantizer
	{
	public:
		static void fit(Phrase &phrase);
		static void asPlayed(Phrase &phrase);
		// These notes follow the grid again, or leave it for the time they were played at.
		static void hold(Phrase &phrase, const Phrase::Notes &notes, bool toGrid);

		// The nearest place of the grid, swing included.
		static double nearest(const Quantize &to, double time);
		static double reach(const Quantize &to); // quarter notes: the furthest an end can go
		// The same stroke of the hand, wherever the grid has brought it.
		static bool isSame(const PhraseNote &a, const PhraseNote &b);
		// Played just before the loop turned, it became the first note of the next one.
		static bool turned(const Phrase &phrase, const PhraseNote &note) { return note.drift > 0.5 * (phrase.loopEnd - phrase.loopStart); }

	private:
		class Stretch;
		static double fitted(const Quantize &to, double time) { return time + to.strength * (nearest(to, time) - time); }
		template <class Which>
		static void release(Phrase &phrase, Which which, bool placed);
	};
}
