// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include <juce_core/juce_core.h>
#include "models/rolls/Phrase.hpp"

namespace instrument
{
	// The words of a phrase as a page: a bar, a line. A word belongs to the bar it begins in; those that have no note wait at the end of their
	// line, and a page may be written before any note is.
	class SongText
	{
	public:
		static constexpr int WAITS = -1;
		struct Syllable
		{
			int line = 0;
			int note = WAITS; // of the phrase
			SungWord word;
		};
		SongText() = default;
		SongText(const Phrase &phrase, double bar);

		int lines() const { return count; }
		const std::vector<Syllable> &all() const { return syllables; } // in the order they are sung, but the vowels that go on
		const std::vector<Syllable> &written() const { return everything; }
		std::vector<SungWord> words(int line) const; // with the vowels that go on before another one
		juce::String text(int line) const; // as it would be typed
		int waiting(int line) const;	   // how many have no note
		std::vector<std::size_t> notesOf(int line) const; // with those that hold a vowel, and those without a word
		int syllableOf(int note) const; // its place in all(), or that of the vowel it holds; WAITS when it says nothing

		// Another line, on the notes of that one: too many syllables wait, and the last vowel goes on over the notes that are left.
		static void setLine(Phrase &phrase, double bar, int line, const std::vector<SungWord> &words);
		// Other notes came under the song: each line goes on those of its bar.
		static void carry(const Phrase &from, Phrase &to, double bar);
		// The whole page as it was typed. The lines and the words that were there already keep the sounds that were chosen for them.
		// Reads the whole song again by another spelling. What was touched by hand, or drawn by the dice, keeps its sounds.
		static void spell(Phrase &phrase, double bar, Spelling spelling);
		static void setPage(Phrase &phrase, double bar, const juce::StringArray &typed);

	private:
		std::vector<Syllable> everything, syllables; // with the vowels that go on, and without
		std::vector<int> lineOf; // of each note
		int count = 1;
	};
}
