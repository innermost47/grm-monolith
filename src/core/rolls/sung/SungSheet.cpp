// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/rolls/sung/SungSheet.h"
#include <algorithm>
#include <cmath>

namespace instrument
{
	namespace
	{
		int barOf(const PhraseNote &note, double bar) { return static_cast<int>(std::floor(note.start / std::max(bar, 1.0e-6) + 1.0e-6)); }

		// After those that are before it in the song, or before those that are on its line.
		void wait(Phrase &phrase, SungWord word, int line, bool first)
		{
			word.line = line;
			word.parted = false;
			auto &all = phrase.waiting;
			all.insert(std::find_if(all.begin(), all.end(), [&](const SungWord &w) { return first ? w.line >= line : w.line > line; }), std::move(word));
		}
	}

	std::size_t SungSheet::write(Phrase &phrase, double bar, std::size_t first, const std::vector<SungWord> &words)
	{
		auto at = first;
		for (const auto &word : words)
		{
			if (at >= phrase.notes.size())
				wait(phrase, word, phrase.notes.empty() ? word.line : barOf(phrase.notes.back(), bar), false);
			else
			{
				auto &own = phrase.notes[at++].word;
				const float stress = own.stress;
				own = word;
				own.stress = std::max(stress, word.stress);
				own.line = 0;
				own.parted = false;
			}
		}
		settle(phrase, bar);
		return at;
	}

	void SungSheet::settle(Phrase &phrase, double bar)
	{
		auto free = phrase.notes.size();
		while (free > 0 && phrase.notes[free - 1].word.none())
			--free;
		for (; free < phrase.notes.size() && !phrase.waiting.empty(); ++free)
			if (auto &next = phrase.waiting.front(); next.line <= barOf(phrase.notes[free], bar))
			{
				phrase.notes[free].word = next;
				phrase.notes[free].word.line = 0;
				if (free > 0)
					phrase.notes[free - 1].word.parted = false;
				phrase.waiting.erase(phrase.waiting.begin());
			}
	}

	void SungSheet::slide(Phrase &phrase, double bar, std::size_t from, bool later)
	{
		auto &notes = phrase.notes;
		if (from >= notes.size())
			return;
		if (later)
		{
			if (!notes.back().word.none())
				wait(phrase, notes.back().word, barOf(notes.back(), bar), true);
			for (auto i = notes.size() - 1; i > from; --i)
				notes[i].word = notes[i - 1].word;
			notes[from].word = {};
			return;
		}
		if (from == 0)
			return;
		for (auto i = from; i < notes.size(); ++i)
			notes[i - 1].word = notes[i].word;
		notes.back().word = {};
		settle(phrase, bar);
	}

	void SungSheet::silence(Phrase &phrase, const Phrase::Notes &wanted)
	{
		for (auto &note : phrase.notes)
			if (std::find(wanted.begin(), wanted.end(), note) != wanted.end())
				note.word = {};
	}

	std::vector<SungWord> SungSheet::all(const Phrase &phrase)
	{
		std::vector<SungWord> words;
		for (const auto &note : phrase.notes)
			if (!note.word.none())
				words.push_back(note.word);
		words.insert(words.end(), phrase.waiting.begin(), phrase.waiting.end());
		return words;
	}
}
