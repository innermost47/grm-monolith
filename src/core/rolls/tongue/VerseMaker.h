// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstdint>
#include <optional>
#include <vector>
#include "core/rolls/tongue/Luck.h"
#include "models/rolls/SongDice.hpp"
#include "models/speech/SungWord.hpp"

namespace instrument
{
	// Lines said in a tongue, on the notes that are there: a struck syllable on a strong beat, an open one where the voice stays, words that come
	// back, and ends that rhyme.
	class VerseMaker
	{
	public:
		struct Place // of one syllable
		{
			bool beat = false, strong = false; // strong: the beat the ear leans on
			bool lasts = false;				   // the voice stays there
			bool quick = false;				   // one of a run
		};
		struct Line
		{
			std::vector<Place> places;
			std::optional<Syllable> kept; // the line is there already: the end it has, for those that answer it
			bool stays = false;
			std::vector<Syllable> before; // what it said: the dice never answer the same
		};
		static std::vector<std::vector<SungWord>> draw(const Tongue &tongue, RhymeScheme scheme, const std::vector<Line> &lines, std::uint32_t seed); // empty for those that stay

	private:
		using Words = std::vector<Tongue::Word>;
		VerseMaker(const Tongue &spoken, std::uint32_t seed) : tongue(spoken), luck(seed) {}
		Words line(const std::vector<Place> &places, const Syllable *rhyme, const Words &taken, const std::vector<Syllable> &before);
		static std::vector<Syllable> said(const Words &words);
		static double fits(const Words &words, const std::vector<Place> &places);
		Tongue tongue; // with the words a rhyme asked for
		Luck luck;
	};
}
