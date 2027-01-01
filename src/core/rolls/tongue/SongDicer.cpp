// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/rolls/tongue/SongDicer.h"
#include <algorithm>
#include <cmath>
#include <iterator>
#include "core/rolls/sung/SongText.h"
#include "core/rolls/tongue/BolMaker.h"
#include "core/rolls/tongue/TongueMaker.h"
#include "core/rolls/tongue/VerseMaker.h"

namespace instrument
{
	namespace
	{
		// Estimates.
		constexpr double SHORTEST = 0.09; // s: under that, a note is an ornament: it holds the vowel of the one before
		constexpr double RUNS = 0.2;	  // s: so short, a stroke is one of a run
		constexpr double LASTS = 1.5;	  // quarters: the voice stays there
		constexpr double SLIGHT = 1.0e-3; // quarters

		VerseMaker::Place placeOf(const SequencerGrid &grid, double at, double length)
		{
			const double step = at / grid.quarters();
			const auto nearest = static_cast<int>(std::lround(step));
			const bool written = std::abs(step - nearest) * grid.quarters() < SLIGHT;
			const int strength = written ? grid.strength(nearest) : 3;
			// Of the beats of a bar, one in two leans, from the first.
			return {strength <= 1, strength == 0 || (strength == 1 && grid.groupOf(nearest) % 2 == 0), length >= LASTS};
		}
		// Nothing is written yet: a syllable for each half of a beat, the last one stays.
		std::vector<VerseMaker::Place> bare(const SequencerGrid &grid)
		{
			std::vector<VerseMaker::Place> places;
			const double beat = 4.0 / grid.denominator(), half = grid.denominator() < 8 ? beat / 2.0 : beat;
			for (double at = 0.0; at < grid.barQuarters() - SLIGHT; at += half)
				places.push_back(placeOf(grid, at, half));
			places.back().lasts = true;
			return places;
		}
	}

	void SongDicer::tongue(Phrase &phrase, std::uint32_t seed) { phrase.dice.tongue = std::make_shared<const Tongue>(TongueMaker::draw(seed)); }

	SongDicer::Lines SongDicer::verse(const Phrase &phrase, const Time &time, std::uint32_t seed, int only)
	{
		if (!phrase.dice.speaks())
			return {};
		const auto stays = [&](int line) { return only == EVERY ? phrase.dice.kept.count(line) != 0 : line != only; };
		return answer(phrase, time, seed, {SongText(phrase, time.grid.barQuarters()).lines(), stays, [only](int line) { return line == only; }});
	}

	SongDicer::Lines SongDicer::answer(const Phrase &phrase, const Time &time, std::uint32_t seed, const Asked &wanted)
	{
		const SongText text(phrase, time.grid.barQuarters());
		const auto count = static_cast<std::size_t>(wanted.lines);
		std::vector<VerseMaker::Line> asked(count);
		std::vector<std::vector<bool>> holds(count); // of its notes, those that say nothing of their own
		for (std::size_t i = 0; i < count; ++i)
		{
			const int line = static_cast<int>(i);
			const auto notes = text.notesOf(line);
			const auto words = text.words(line);
			auto &one = asked[i];
			one.stays = wanted.stays(line);
			if (one.stays && !words.empty() && !words.back().sounds.silent())
				one.kept = words.back().sounds;
			for (const auto &word : words)
				if (!word.holds)
					one.before.push_back(word.sounds);
			if (notes.empty())
			{
				if (phrase.notes.empty() || !words.empty() || wanted.always(line))
					one.places = bare(time.grid);
				continue;
			}
			for (const auto n : notes)
			{
				const auto &note = phrase.notes[n];
				const bool held = !phrase.dice.bols && n > 0 && !holds[i].empty() && note.length < SHORTEST * time.pace && phrase.notes[n - 1].end() >= note.start - SLIGHT;
				holds[i].push_back(held);
				if (!held)
				{
					one.places.push_back(placeOf(time.grid, note.start, note.length));
					one.places.back().quick = note.length < RUNS * time.pace;
				}
			}
		}
		const int beats = static_cast<int>(std::lround(time.grid.barQuarters() * time.grid.denominator() / 4.0));
		auto drawn = phrase.dice.bols ? BolMaker::draw(asked, beats, seed) : VerseMaker::draw(*phrase.dice.tongue, phrase.dice.scheme, asked, seed);
		Lines lines(count);
		for (std::size_t i = 0; i < count; ++i)
		{
			if (asked[i].stays || asked[i].places.empty())
				continue;
			auto &line = lines[i].emplace();
			auto next = drawn[i].begin();
			for (const bool held : holds[i])
			{
				if (!held)
				{
					line.push_back(std::move(*next++));
					continue;
				}
				SungWord vowel;
				vowel.holds = vowel.sounds.tied = true;
				line.push_back(vowel);
			}
			std::move(next, drawn[i].end(), std::back_inserter(line));
		}
		return lines;
	}

	void SongDicer::roll(Phrase &phrase, const Time &time, std::uint32_t seed, int only)
	{
		if (!phrase.dice.speaks())
			tongue(phrase, ~seed);
		put(phrase, time, verse(phrase, time, seed, only));
	}

	int SongDicer::under(const Phrase &phrase, const Time &time)
	{
		const SongText text(phrase, time.grid.barQuarters());
		int line = text.lines();
		while (line > 0 && text.words(line - 1).empty())
			--line;
		return line;
	}

	int SongDicer::more(Phrase &phrase, const Time &time, std::uint32_t seed)
	{
		if (!phrase.dice.speaks())
			tongue(phrase, ~seed);
		const int first = under(phrase, time), end = std::min(first + STANZA, SungWord::MOST_LINES);
		for (int line = first; line < end; ++line)
			phrase.dice.kept.erase(line); // the padlock of a line that said nothing
		put(phrase, time, answer(phrase, time, seed, {end, [first](int line) { return line < first; }, [first](int line) { return line >= first; }}));
		return first;
	}

	void SongDicer::put(Phrase &phrase, const Time &time, const Lines &lines)
	{
		for (std::size_t i = 0; i < lines.size(); ++i)
			if (lines[i])
				SongText::setLine(phrase, time.grid.barQuarters(), static_cast<int>(i), *lines[i]);
	}
}
