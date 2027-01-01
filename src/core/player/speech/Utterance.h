// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/speech/Syllable.hpp"

namespace instrument
{
	class Diction;

	// Puts syllables in time. A vowel falls on the beat, its consonants come just before (Sundberg & Bauer-Huppmann, "When does a sung tone start?",
	// J. Voice 21, 2007): with some time ahead they take it, played on the spot they come first and the vowel follows. The consonants that shut a
	// syllable are said when the note is left, or just before the next. However short its note, a syllable is said whole: what is left of it when the
	// next one comes is hurried, and the next takes a little less time before its own vowel, so that the song is never behind for long.
	class Utterance
	{
	public:
		static constexpr double AT_ONCE = -1.0;
		static constexpr double INSTEAD = -2.0; // at once, in place of what was begun last: fingers that correct themselves
		void reset() { *this = {}; }
		// `lead`: s, until the vowel is wanted.
		// `ready`: 0 to 1, how much of its first consonant is made already, after a silence.
		void begin(Diction &mouth, const Syllable &syllable, double lead, double ready = 0.0);
		// The note is left: s, until all of it is said.
		// `breathes`: 0 to 1, how long the breath of a last p, t or k is heard.
		double finish(Diction &mouth, double breathes = 0.5);
		// s, that the consonants before the vowel take, once `previous` is shut.
		static double before(const Syllable &syllable, const Syllable *previous = nullptr);
		static double after(const Syllable &syllable); // and those that shut it
		static double lengthOf(const Syllable::Sound &sound); // when nobody hurries
		static constexpr double LEAST = 0.35; // of its time: said faster, a consonant is lost (estimate)

	private:
		void follow(Diction &mouth, const Syllable &next, double at, double share, double first = 1.0); // the last one, from then
		double close(Diction &mouth, double at, double share); // the end of the last one, from then: when it is over
		double settle(Diction &mouth, double now); // when the next one may begin: what is left of the last one is hurried
		Syllable left;		  // what is said now
		bool ending = false;  // and its end already
		bool holding = false; // a consonant that waits for its vowel
		double since = 0.0;	  // s, when the last one was begun
		bool whole = false;	  // it has more than a vowel, that a short note would cut
		double opened = 0.0;  // s, when its vowel comes
		double shut = 0.0, over = 0.0, puff = 0.0; // s, when its end begins, and is said
	};
}
