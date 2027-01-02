// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include <vector>
#include "models/speech/SpeltPiece.hpp"

namespace instrument
{
	// A word of a line while it is read: its letters as LetterRules writes them, then what they say.
	struct SpeltWord
	{
		std::string letters;
		bool stops = false; // something is written after it: nothing is carried over to the next word
		std::vector<SpeltPiece> pieces;
		std::vector<int> places, cuts; // positions in the typed word, and syllable boundaries chosen by the artist
	};
}
