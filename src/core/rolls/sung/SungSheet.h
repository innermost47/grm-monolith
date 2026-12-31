// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/rolls/Phrase.hpp"

namespace instrument
{
	// The words of a phrase: a syllable on each note, in the order they are sung. Those that have no note wait (Phrase::waiting) and take the next
	// ones that are written.
	class SungSheet
	{
	public:
		// From that note on. The notes after the last word keep theirs. Returns the note that comes next.
		static std::size_t write(Phrase &phrase, std::size_t first, const std::vector<SungWord> &words);
		static void settle(Phrase &phrase); // those that wait go on the notes without words after the last one that has some
		static void slide(Phrase &phrase, std::size_t from, bool later); // the words, from that note, go one note further, or back onto the one before
		static void silence(Phrase &phrase, const Phrase::Notes &notes); // takes the words of those
		static std::vector<SungWord> all(const Phrase &phrase); // with those that wait
	};
}
