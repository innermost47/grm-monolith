// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/speech/VowelSpot.hpp"

namespace instrument
{
	// Where the vowels stand beside each other, by what is heard of them, and what the organs do anywhere between: a mouth goes from one to the
	// other without a step.
	class VowelMap
	{
	public:
		static int count();
		static int vowel(int index); // of SpokenSounds, those of the keys first
		static VowelSpot spot(int index);
		static VowelSpot spotOf(int sound); // in the middle when it is not there
		static int nearest(VowelSpot at); // of SpokenSounds
		// Where the organs of that person stand there: as SpokenSound::stands.
		static void stand(int person, VowelSpot at, double *organs);
	};
}
