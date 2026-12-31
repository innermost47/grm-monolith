// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/rolls/sung/SungSheet.h"
#include <algorithm>

namespace instrument
{
	std::size_t SungSheet::write(Phrase &phrase, std::size_t first, const std::vector<SungWord> &words)
	{
		auto at = first;
		for (const auto &word : words)
		{
			if (at >= phrase.notes.size())
				phrase.waiting.push_back(word);
			else
			{
				auto &own = phrase.notes[at++].word;
				const float stress = own.stress;
				own = word;
				own.stress = std::max(stress, word.stress);
			}
		}
		settle(phrase);
		return at;
	}

	void SungSheet::settle(Phrase &phrase)
	{
		auto free = phrase.notes.size();
		while (free > 0 && phrase.notes[free - 1].word.none())
			--free;
		while (free < phrase.notes.size() && !phrase.waiting.empty())
		{
			phrase.notes[free++].word = phrase.waiting.front();
			phrase.waiting.erase(phrase.waiting.begin());
		}
	}

	void SungSheet::slide(Phrase &phrase, std::size_t from, bool later)
	{
		auto &notes = phrase.notes;
		if (from >= notes.size())
			return;
		if (later)
		{
			if (!notes.back().word.none())
				phrase.waiting.insert(phrase.waiting.begin(), notes.back().word);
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
		settle(phrase);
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
