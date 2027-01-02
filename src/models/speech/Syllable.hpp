// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <cstdint>
#include "models/speech/VowelSpot.hpp"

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
			bool placed = false;	// a vowel anywhere on the map (VowelMap); `which` is then the nearest that has a name
			VowelSpot spot;
			std::int8_t shape = -1; // percent along this sound’s path, -1 follows the singer
			bool operator==(const Sound &o) const { return which == o.which && shape == o.shape && puffed == o.puffed && drawn == o.drawn && placed == o.placed && (!placed || spot == o.spot); }
			bool operator!=(const Sound &o) const { return !(*this == o); }
		};
		using Group = std::array<Sound, MOST>; // the first empty one ends it
		Group before{}, vowels{}, after{};
		bool tied = false; // it goes on with the vowel of the note before

		bool silent() const { return before[0].which < 0 && vowels[0].which < 0 && after[0].which < 0; }
		bool operator==(const Syllable &o) const { return before == o.before && vowels == o.vowels && after == o.after && tied == o.tied; }
	};
}
