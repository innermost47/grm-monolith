// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include <juce_core/juce_core.h>
#include "models/speech/Spelling.hpp"
#include "models/speech/SungWord.hpp"

namespace instrument
{
	// A first reading of what is typed, whatever the language: a letter, a sound, unless a spelling is chosen. The signs of the phonetic alphabet are taken as they are, and the
	// artist has the last word.
	class WordReader
	{
	public:
		static SungWord read(const juce::String &syllable); // one: "sil"; "_" holds the vowel of the note before
		// A line, syllable after syllable. A word is cut where a mouth would open again; its hyphens, when it has some, decide.
		static std::vector<SungWord> line(const juce::String &text, Spelling spelling = Spelling::Letters);
		static juce::String text(const std::vector<SungWord> &words); // as it would be typed

		static juce::String spell(const Syllable &sounds); // its signs, for a syllable that was made with the mouth

	private:
		static std::vector<SungWord> spelt(const juce::StringArray &tokens, Spelling spelling);
		static juce::StringArray split(const juce::String &word);
	};
}
