// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include <juce_core/juce_core.h>
#include "models/speech/SpeltPiece.hpp"
#include "models/speech/SungWord.hpp"

namespace instrument
{
	// Cuts a word that was read into the syllables that are heard: one vowel each, never one for letters that are silent.
	class SyllableCutter
	{
	public:
		// What a syllable says, its consonants around its vowels.
		static Syllable group(const std::vector<int> &sounds);
		// `typed`: the word with all that was typed around its letters; `places`: where each letter that was read stands in it;
		// `cuts`: the letters a hyphen of the artist stands before. Those cuts are kept, and a silent e that is left alone is heard.
		static std::vector<SungWord> cut(const juce::String &typed, const std::vector<int> &places, const std::vector<int> &cuts, std::vector<SpeltPiece> pieces);
	};
}
