// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/rolls/tongue/SongDicer.h"
#include <cmath>
#include <iterator>
#include "core/rolls/sung/SongText.h"
#include "core/rolls/tongue/TongueMaker.h"
#include "core/rolls/tongue/VerseMaker.h"

namespace instrument
{
	namespace
	{
		// Estimates.
		constexpr double SHORTEST = 0.09; // s: under that, a note is an ornament: it holds the vowel of the one before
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
		if (phrase.dice.tongue == nullptr)
			return {};
		const SongText text(phrase, time.grid.barQuarters());
		const auto count = static_cast<std::size_t>(text.lines());
		std::vector<VerseMaker::Line> asked(count);
		std::vector<std::vector<bool>> holds(count); // of its notes, those that say nothing of their own
		for (std::size_t i = 0; i < count; ++i)
		{
			const int line = static_cast<int>(i);
			const auto notes = text.notesOf(line);
			const auto words = text.words(line);
			auto &one = asked[i];
			one.stays = only == EVERY ? phrase.dice.kept.count(line) != 0 : line != only;
			if (one.stays && !words.empty() && !words.back().sounds.silent())
				one.kept = words.back().sounds;
			for (const auto &word : words)
				if (!word.holds)
					one.before.push_back(word.sounds);
			if (notes.empty())
			{
				if (phrase.notes.empty() || !words.empty() || line == only)
					one.places = bare(time.grid);
				continue;
			}
			for (const auto n : notes)
			{
				const auto &note = phrase.notes[n];
				const bool held = n > 0 && !holds[i].empty() && note.length < SHORTEST * time.pace && phrase.notes[n - 1].end() >= note.start - SLIGHT;
				holds[i].push_back(held);
				if (!held)
					one.places.push_back(placeOf(time.grid, note.start, note.length));
			}
		}
		auto drawn = VerseMaker::draw(*phrase.dice.tongue, phrase.dice.scheme, asked, seed);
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
		if (phrase.dice.tongue == nullptr)
			tongue(phrase, ~seed);
		const auto lines = verse(phrase, time, seed, only);
		for (std::size_t i = 0; i < lines.size(); ++i)
			if (lines[i])
				SongText::setLine(phrase, time.grid.barQuarters(), static_cast<int>(i), *lines[i]);
	}
}
