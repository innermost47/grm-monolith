// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstddef>

namespace instrument
{
	// One sound of a sung line where it is heard, in quarters of the phrase: before its note for the consonants that open a syllable.
	struct SungSound
	{
		enum class Part { Before, Vowel, After };
		std::size_t note = 0; // of the phrase
		Part part = Part::Vowel;
		int place = 0;		  // in its part of the syllable
		int sound = -1;		  // of SpokenSounds, or -1: the vowel of the mouth
		bool held = false;	  // the vowel of the note before goes on
		double start = 0.0, length = 0.0;
		double end() const { return start + length; }
	};
}
