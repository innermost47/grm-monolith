// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>

namespace instrument
{
	// How many of the world's languages have each sound: 3 020 inventories of PHOIBLE 2.0 (Moran and McCloy, 2019, phoible.org), counted by
	// tools/voice/sound_shares.py. A sound that hardly comes without another one is only drawn with it.
	struct SoundShare
	{
		const char *signs;			  // of SpokenSounds, apart: "t sh" are one consonant made of two
		double share;				  // 0 to 1
		const char *needs = nullptr;  // signs
	};
	class SoundShares
	{
	public:
		static const std::vector<SoundShare> &vowels(), &nasals(), &consonants();
		static double of(const char *signs); // 0 when it is not there
	};
}
