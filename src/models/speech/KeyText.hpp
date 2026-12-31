// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/speech/SungWord.hpp"

namespace instrument
{
	// What the keys of a module say, one after the other: the words of its song.
	struct KeyText
	{
		struct Syllable
		{
			SungWord word;
			bool begins = false; // a line
			bool waits = false;	 // no note has it yet
		};
		std::vector<Syllable> syllables;
	};
}
