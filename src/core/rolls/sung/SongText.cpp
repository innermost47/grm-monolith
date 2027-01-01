// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/rolls/sung/SongText.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include "core/player/speech/WordReader.h"

namespace instrument
{
	namespace
	{
		constexpr double SLIGHT = 1.0e-6; // quarters

		// The words of a line that were already there keep what the artist made of them. Those that were only read are read again: what they say
		// depends on the words around them.
		std::vector<SungWord> kept(std::vector<SungWord> words, const std::vector<SungWord> &before, Spelling spelling)
		{
			const auto read = WordReader::line(WordReader::text(before), spelling);
			const auto touched = [&](std::size_t i) { return before[i].chosen || read.size() != before.size() || !(read[i].sounds == before[i].sounds); };
			std::size_t from = 0;
			for (auto &word : words)
			{
				const auto same = std::find_if(before.begin() + static_cast<std::ptrdiff_t>(from), before.end(), [&](const SungWord &old) { return old.text == word.text && old.holds == word.holds; });
				if (same == before.end())
					continue;
				const auto place = static_cast<std::size_t>(same - before.begin());
				const auto fresh = word;
				word = *same;
				word.joins = fresh.joins;
				if (!touched(place))
					word.sounds = fresh.sounds;
				from = place + 1;
			}
			return words;
		}
	}

	SongText::SongText(const Phrase &phrase, double bar)
	{
		bar = std::max(bar, SLIGHT);
		count = std::max(1, static_cast<int>(std::ceil(phrase.length / bar - SLIGHT)));
		std::vector<Syllable> onNotes; // with the vowels that go on
		int line = 0;
		bool joined = false;
		for (std::size_t i = 0; i < phrase.notes.size(); ++i)
		{
			const auto &note = phrase.notes[i];
			if (!joined) // a word that goes on stays on its line
				line = static_cast<int>(std::floor(note.start / bar + SLIGHT));
			lineOf.push_back(line);
			count = std::max(count, line + 1);
			if (!note.word.holds)
				joined = note.word.joins && !note.word.parted;
			if (!note.word.none())
				onNotes.push_back({line, static_cast<int>(i), note.word});
		}
		for (const auto &word : phrase.waiting)
			count = std::max(count, word.line + 1);
		for (int l = 0; l < count; ++l)
		{
			std::copy_if(onNotes.begin(), onNotes.end(), std::back_inserter(everything), [l](const Syllable &s) { return s.line == l; });
			for (const auto &word : phrase.waiting)
				if (word.line == l)
					everything.push_back({l, WAITS, word});
		}
		std::copy_if(everything.begin(), everything.end(), std::back_inserter(syllables), [](const Syllable &s) { return !s.word.holds; });
	}

	std::vector<SungWord> SongText::words(int line) const
	{
		std::vector<SungWord> found;
		for (const auto &one : everything)
			if (one.line == line)
				found.push_back(one.word);
		while (!found.empty() && found.back().holds) // the last vowel goes on by itself
			found.pop_back();
		return found;
	}

	juce::String SongText::text(int line) const { return WordReader::text(words(line)); }

	int SongText::waiting(int line) const
	{
		return static_cast<int>(std::count_if(syllables.begin(), syllables.end(), [line](const Syllable &s) { return s.line == line && s.note == WAITS; }));
	}

	std::vector<std::size_t> SongText::notesOf(int line) const
	{
		std::vector<std::size_t> found;
		for (std::size_t i = 0; i < lineOf.size(); ++i)
			if (lineOf[i] == line)
				found.push_back(i);
		return found;
	}

	int SongText::syllableOf(int note) const
	{
		int found = WAITS;
		for (std::size_t i = 0; i < syllables.size(); ++i)
			if (syllables[i].note != WAITS && syllables[i].note <= note)
				found = static_cast<int>(i);
		return found;
	}

	void SongText::setLine(Phrase &phrase, double bar, int line, const std::vector<SungWord> &words)
	{
		const auto notes = SongText(phrase, bar).notesOf(line);
		for (std::size_t k = 0; k < notes.size(); ++k)
		{
			auto &word = phrase.notes[notes[k]].word;
			word = {};
			if (k < words.size())
				word = words[k];
			else if (!words.empty())
				word.holds = word.sounds.tied = true;
			word.line = 0;
			word.parted = false;
		}
		if (!notes.empty() && words.size() > notes.size()) // the next line is not the end of its word
			phrase.notes[notes.back()].word.parted = phrase.notes[notes.back()].word.joins;
		auto &rest = phrase.waiting;
		rest.erase(std::remove_if(rest.begin(), rest.end(), [line](const SungWord &w) { return w.line == line; }), rest.end());
		auto at = std::find_if(rest.begin(), rest.end(), [line](const SungWord &w) { return w.line > line; });
		for (std::size_t k = std::min(notes.size(), words.size()); k < words.size(); ++k)
		{
			at = rest.insert(at, words[k]);
			at->parted = false;
			(at++)->line = line;
		}
	}

	void SongText::carry(const Phrase &from, Phrase &to, double bar)
	{
		const SongText song(from, bar);
		for (auto &note : to.notes)
			note.word = {};
		to.waiting.clear();
		for (int line = 0; line < song.lines(); ++line)
			if (const auto words = song.words(line); !words.empty())
				setLine(to, bar, line, words);
	}

	void SongText::spell(Phrase &phrase, double bar, Spelling spelling)
	{
		const auto old = std::exchange(phrase.spelling, spelling);
		const SongText before(phrase, bar);
		for (int line = 0; line < before.lines(); ++line)
		{
			const auto said = before.words(line);
			if (said.empty())
				continue;
			// Hyphens stand where the other reading cut: words that were only read are whole again, the others stay as they are.
			const auto read = WordReader::line(WordReader::text(said), old);
			std::vector<SungWord> words;
			juce::String typed;
			const auto flush = [&]
			{
				auto fresh = WordReader::line(typed, spelling);
				words.insert(words.end(), fresh.begin(), fresh.end());
				typed.clear();
			};
			for (std::size_t i = 0; i < said.size();)
			{
				std::size_t end = i;
				while (end + 1 < said.size() && said[end].joins)
					++end;
				++end;
				bool plain = read.size() == said.size();
				for (std::size_t k = i; k < end && plain; ++k)
					plain = !said[k].chosen && !said[k].holds && read[k].sounds == said[k].sounds;
				if (plain)
				{
					for (std::size_t k = i; k < end; ++k)
						typed << juce::String(juce::CharPointer_UTF8(said[k].text.c_str()));
					typed << (said[end - 1].joins ? "- " : " ");
				}
				else
				{
					flush();
					words.insert(words.end(), said.begin() + static_cast<std::ptrdiff_t>(i), said.begin() + static_cast<std::ptrdiff_t>(end));
				}
				i = end;
			}
			flush();
			setLine(phrase, bar, line, words);
		}
	}

	void SongText::setPage(Phrase &phrase, double bar, const juce::StringArray &typed)
	{
		const SongText before(phrase, bar);
		const int lines = std::max(before.lines(), std::min(typed.size(), SungWord::MOST_LINES));
		std::vector<bool> used(static_cast<std::size_t>(before.lines()));
		const auto old = [&](int line) { return line < before.lines() ? before.text(line) : juce::String(); };
		std::vector<std::vector<SungWord>> page(static_cast<std::size_t>(lines));
		std::vector<bool> changed(static_cast<std::size_t>(lines));
		for (int line = 0; line < lines; ++line)
		{
			const auto wanted = typed[line].trim();
			const auto i = static_cast<std::size_t>(line);
			changed[i] = wanted != old(line);
			if (!changed[i])
			{
				if (line < before.lines())
					used[i] = true;
				continue;
			}
			// A line may have moved, when another was put before it.
			int from = line;
			for (int other = 0; other < before.lines(); ++other)
				if (!used[static_cast<std::size_t>(other)] && other != line && wanted.isNotEmpty() && old(other) == wanted)
				{
					from = other;
					break;
				}
			if (from < before.lines() && from != line)
				used[static_cast<std::size_t>(from)] = true;
			page[i] = kept(WordReader::line(wanted, phrase.spelling), from < before.lines() ? before.words(from) : std::vector<SungWord>{}, phrase.spelling);
		}
		for (int line = 0; line < lines; ++line)
			if (changed[static_cast<std::size_t>(line)])
				setLine(phrase, bar, line, page[static_cast<std::size_t>(line)]);
	}
}
