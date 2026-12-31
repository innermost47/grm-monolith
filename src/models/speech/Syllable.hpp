// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <cstdint>

namespace instrument
{
	// What one note says: consonants that end on its beat, vowels, consonants that shut it. Without a word, the mouth stays as the player holds it.
	struct Syllable
	{
		static constexpr int MOST = 5; // of each
		struct Sound
		{
			std::int8_t which = -1; // of SpokenSounds
			bool puffed = false;	// it lets go with a breath
			bool drawn = false;		// twice as long
			bool operator==(const Sound &o) const { return which == o.which && puffed == o.puffed && drawn == o.drawn; }
		};
		using Group = std::array<Sound, MOST>; // the first empty one ends it
		Group before{}, vowels{}, after{};
		bool tied = false; // it goes on with the vowel of the note before

		bool silent() const { return before[0].which < 0 && vowels[0].which < 0 && after[0].which < 0; }
		bool operator==(const Syllable &o) const { return before == o.before && vowels == o.vowels && after == o.after && tied == o.tied; }
	};
}
