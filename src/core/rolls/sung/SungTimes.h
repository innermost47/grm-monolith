// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/rolls/Phrase.hpp"
#include "models/speech/SungSound.hpp"

namespace instrument
{
	// When each sound of a written line is heard, as SungLine and Utterance put them: the vowel on the note, its consonants before.
	class SungTimes
	{
	public:
		static std::vector<SungSound> of(const Phrase &phrase, double secondsPerQuarter);
		// What a note says by itself: when it holds a vowel that a rest has cut, that vowel again.
		static Syllable saidBy(const Phrase &phrase, const PhraseNote &note);
		static constexpr double TOUCH = 1.0 / 64.0; // quarters: closer than that, two notes are on one breath
	};
}
