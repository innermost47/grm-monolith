// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/rolls/tongue/Luck.h"
#include "models/speech/Tongue.hpp"

namespace instrument
{
	// New words of a tongue: its sounds, its syllables, its harmony, and the place where it strikes them.
	class WordCoiner
	{
	public:
		WordCoiner(const Tongue &spoken, Luck &itsLuck) : tongue(spoken), luck(itsLuck) {}
		Tongue::Word small();
		Tongue::Word word(const Syllable *rhyme = nullptr); // its last syllable ends as that one
		static bool rhymes(const Syllable &a, const Syllable &b) { return a.vowels == b.vowels && a.after == b.after; }

	private:
		enum class Side { Any, Front, Back };
		Syllable syllable(Side side, bool bare = false); // bare: nothing before its vowel
		const Tongue &tongue;
		Luck &luck;
	};
}
