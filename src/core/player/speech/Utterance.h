// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/speech/Syllable.hpp"

namespace instrument
{
	class Diction;

	// Puts syllables in time. A vowel falls on the beat, its consonants come just before (Sundberg & Bauer-Huppmann, "When does a sung tone start?",
	// J. Voice 21, 2007): with some time ahead they take it, played on the spot they come first and the vowel follows. The consonants that shut a
	// syllable are said when the note is left, or just before the next.
	class Utterance
	{
	public:
		static constexpr double AT_ONCE = -1.0;
		void reset() { left = {}; ending = false; }
		// `lead`: s, until the vowel is wanted.
		void begin(Diction &mouth, const Syllable &syllable, double lead);
		// The note is left: s, until all of it is said.
		double finish(Diction &mouth);
		// s, that the consonants before the vowel take, once `previous` is shut.
		static double before(const Syllable &syllable, const Syllable *previous = nullptr);
		static double after(const Syllable &syllable); // and those that shut it

	private:
		double close(Diction &mouth, double at, double share); // the end of the last one, from then: when it is over
		Syllable left;		  // what is said now
		bool ending = false;  // and its end already
	};
}
