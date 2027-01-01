// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include <vector>
#include "models/speech/SpeltPiece.hpp"

namespace instrument
{
	// Reads a word by the habits of a spelling, the first rule that fits at each letter, after H. S. Elovitz et al., "Letter-to-sound rules for
	// automatic translation of English text to phonetics" (1976). Letters are plain ASCII here, accents as digits: 1 e acute, 2 e grave, circumflex or
	// diaeresis, 3 c cedilla, 5 o circumflex, 6 oe as one letter, 7 i diaeresis. Sounds are in X-SAMPA (J. C. Wells, 1995), a space between two.
	class LetterRules
	{
	public:
		// Around the letters, choices apart by a space: _ an edge (before: an apostrophe too), V a vowel, C a consonant, * any number of consonants,
		// E a front vowel, N what is neither m, n nor a vowel, or the end, S an end that is not heard, F the same after a silent e.
		struct Rule { const char *before, *letters, *after, *sounds; };
		struct Word { const char *typed, *sounds; }; // whole words that follow no rule; | between syllables, on both sides
		template <std::size_t R, std::size_t W>
		LetterRules(const Rule (&rules)[R], const Word (&words)[W]) : LetterRules(rules, R, words, W) {}

		static constexpr char MUTE = '8'; // in place of the letters of an ending that the line around makes silent
		static std::string plain(char32_t letter); // as the rules write it, or nothing
		std::vector<SpeltPiece> read(const std::string &word) const;
		bool known(const std::string &word) const; // one of the whole words
		static std::vector<int> soundsOf(const std::string &signs);

	private:
		LetterRules(const Rule *rules, std::size_t ruleCount, const Word *words, std::size_t wordCount);
		const Word *find(const std::string &word) const;
		void letters(const std::string &word, int from, int to, std::vector<SpeltPiece> &into) const;
		std::vector<Rule> table;
		std::vector<Word> whole;
	};
}
