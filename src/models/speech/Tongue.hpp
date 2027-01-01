// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstdint>
#include <vector>
#include "models/speech/Syllable.hpp"

namespace instrument
{
	// A tongue nobody speaks: its sounds, the shape of its syllables, where its words are struck, and the words it has. Kept whole with the song,
	// never drawn again from a number: another version of the dice would answer something else.
	struct Tongue
	{
		using Sounds = std::vector<std::int8_t>; // of SpokenSounds
		enum class Struck { First, Second, ThirdLast, BeforeLast, Last, Anywhere };
		struct Word
		{
			static constexpr int SMALL = -1;
			std::vector<Syllable> said;
			int struck = SMALL; // the syllable that is, none in the small words that tie the others together
			bool small() const { return struck == SMALL; }
			bool operator==(const Word &o) const { return said == o.said && struck == o.struck; }
		};

		// The most usual first, everywhere: they come back the most.
		std::vector<Sounds> onsets, groups; // what opens a syllable: one consonant (two when they are one, as t and sh), or several
		Sounds vowels, ends;				// ends: what may shut one
		double closed = 0.0;				// how often it is shut, 0 to 1
		Struck struck = Struck::BeforeLast;
		bool agrees = false; // the vowels of a word are all from the front of the mouth, or all from its back
		std::vector<Word> words, small;

		bool operator==(const Tongue &o) const
		{
			return onsets == o.onsets && groups == o.groups && vowels == o.vowels && ends == o.ends && closed == o.closed && struck == o.struck && agrees == o.agrees && words == o.words && small == o.small;
		}
	};
}
