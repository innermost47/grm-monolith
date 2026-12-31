// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/rolls/HeldStroke.hpp"
#include "models/rolls/Phrase.hpp"
#include "models/speech/Syllable.hpp"

namespace instrument
{
	class Engine;

	// One voice along a written line. A vowel falls on its note, so its consonants begin before it: over the end of the note before when the two touch,
	// in the silence otherwise. Notes that touch are on one breath. Audio thread, never allocates.
	class SungLine
	{
	public:
		struct Now
		{
			double position = 0.0; // quarters, in the phrase
			double pace = 2.0;	   // quarters a second
			bool turned = false;   // the loop came round, or the song moved back
			bool fresh = false;	   // it has just come to this phrase
		};
		// `note`: what is written there, nullptr where nothing is. True when what is sung has changed.
		bool play(int track, const Phrase &phrase, const PhraseNote *note, const Now &now, Engine &engine);
		bool rest(int track, Engine &engine); // true when it was singing
		bool sings() const { return sounding; }
		// Quarters until the next consonants begin, if nothing else happens first.
		double untilWords(const Phrase &phrase, double position, double pace) const;

	private:
		struct Coming { const PhraseNote *note = nullptr; double in = 0.0; bool joined = false; }; // quarters from now; joined: on the same breath
		Coming following(const Phrase &phrase, double position) const;
		double leadOf(const Coming &next, double pace) const;
		void begin(int track, const PhraseNote &note, const Syllable &words, double lead, Engine &engine);

		HeldStroke held;
		Syllable saying;
		bool sounding = false;
		bool early = false;	  // its consonants came before its note
		double told = -1.0;	  // the note whose syllable has been said ahead, by its start
	};
}
