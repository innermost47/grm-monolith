// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/rolls/tongue/VerseMaker.h"
#include <algorithm>
#include <iterator>
#include <array>
#include <cstring>
#include "core/player/speech/SpokenSounds.h"
#include "core/rolls/tongue/TongueSpelling.h"
#include "core/rolls/tongue/WordCoiner.h"

namespace instrument
{
	namespace
	{
		constexpr int TRIES = 120, STANZA = 4, COINS = 40, MISSES = 20, THROWS = 4;
		constexpr double SMALL_WORDS = 0.5; // between two others (estimate)
		constexpr double WHIM = 1.5;		// what luck adds to a line: the one that fits best would always be the same (estimate)
		constexpr double AGAIN = 6.0;	// what a line loses when it says all that the one before it on those notes said (estimate)
		constexpr const char *SCHEMES[] = {"AABB", "ABAB", "AABA"};

		double alike(const std::vector<Syllable> &a, const std::vector<Syllable> &b) // 0 to 1
		{
			std::size_t same = 0;
			for (std::size_t i = 0; i < std::min(a.size(), b.size()); ++i)
				same += a[i] == b[i];
			return a.empty() ? 0.0 : static_cast<double>(same) / static_cast<double>(a.size());
		}
		// A mouth that is wide open holds a note best.
		constexpr const char *OPEN[] = {"a", "\xc9\x9b", "\xc9\x94", "\xc3\xa3"};
		bool open(const Syllable &said)
		{
			const auto *sign = said.vowels[0].which < 0 ? "" : SpokenSounds::at(said.vowels[0].which).symbol;
			return std::any_of(std::begin(OPEN), std::end(OPEN), [sign](const char *one) { return std::strcmp(one, sign) == 0; });
		}
	}

	// Struck syllables fall on strong beats and on long notes, in songs of any language (Palmer and Kelly, 1992). The weights are estimates.
	double VerseMaker::fits(const Words &words, const std::vector<Place> &places)
	{
		double score = 0.0;
		std::size_t at = 0;
		for (std::size_t k = 0; k < words.size(); ++k)
		{
			const auto &word = words[k];
			if (k > 0 && word == words[k - 1])
				score -= 4.0;
			else if (!word.small() && std::find(words.begin(), words.begin() + static_cast<std::ptrdiff_t>(k), word) != words.begin() + static_cast<std::ptrdiff_t>(k))
				score -= 1.5;
			if (k > 0 && word.small() && words[k - 1].small())
				score -= 2.0;
			for (std::size_t j = 0; j < word.said.size(); ++j)
			{
				const auto &place = places[at++];
				const bool struck = static_cast<int>(j) == word.struck;
				score += (struck ? 1.0 : -1.0) * (place.strong ? 1.0 : place.beat ? 0.2 : -1.0);
				if (place.lasts)
					score += (word.said[j].after[0].which >= 0 ? -0.6 : 0.4) + (open(word.said[j]) ? 0.4 : 0.0) + (struck ? 0.4 : 0.0);
			}
		}
		return score;
	}

	VerseMaker::Words VerseMaker::line(const std::vector<Place> &places, const Syllable *rhyme, const Words &taken, const std::vector<Syllable> &before)
	{
		WordCoiner coiner(tongue, luck);
		const auto isTaken = [&](const Tongue::Word &word) { return std::find(taken.begin(), taken.end(), word) != taken.end(); };
		Words ends;
		std::copy_if(tongue.words.begin(), tongue.words.end(), std::back_inserter(ends), [&](const Tongue::Word &w) { return (rhyme == nullptr || WordCoiner::rhymes(w.said.back(), *rhyme)) && !isTaken(w); });
		for (int coins = 0; ends.empty() && coins < COINS; ++coins)
			if (auto made = coiner.word(rhyme); !isTaken(made))
			{
				ends.push_back(made);
				tongue.words.push_back(std::move(made));
			}
		Words best;
		for (int thrown = 0; thrown < THROWS && (best.empty() || said(best) == before); ++thrown)
		{
			if (thrown > 0) // the few words that rhyme here only make the line that was there
				ends = {coiner.word(rhyme)};
			best.clear();
			double most = 0.0;
			for (int trial = 0; trial < TRIES; ++trial)
			{
				Words words;
				auto left = places.size();
				auto last = ends.empty() || left < 2 ? luck.early(tongue.small) : luck.early(ends);
				if (last.said.size() > left)
					last = luck.early(tongue.small);
				left -= last.said.size();
				for (int misses = 0; left > 0;)
				{
					const bool small = left == 1 || misses > MISSES || ((words.empty() || !words.back().small()) && luck.falls(SMALL_WORDS));
					const auto &word = luck.early(small ? tongue.small : tongue.words);
					if (word.said.size() > left)
					{
						++misses;
						continue;
					}
					left -= word.said.size();
					words.push_back(word);
				}
				words.push_back(std::move(last));
				if (const double score = fits(words, places) + WHIM * luck.next() - AGAIN * alike(said(words), before); best.empty() || score > most)
				{
					most = score;
					best = std::move(words);
				}
			}
		}
		return best;
	}

	std::vector<Syllable> VerseMaker::said(const Words &words)
	{
		std::vector<Syllable> all;
		for (const auto &word : words)
			all.insert(all.end(), word.said.begin(), word.said.end());
		return all;
	}

	std::vector<std::vector<SungWord>> VerseMaker::draw(const Tongue &spoken, RhymeScheme scheme, const std::vector<Line> &lines, std::uint32_t seed)
	{
		VerseMaker maker(spoken, seed);
		std::vector<std::vector<SungWord>> verse(lines.size());
		struct End { std::optional<Syllable> sound; Words words; };
		std::array<End, 2> ends; // of A and of B
		for (std::size_t i = 0; i < lines.size(); ++i)
		{
			if (i % STANZA == 0)
				ends = {};
			auto &end = ends[static_cast<std::size_t>(SCHEMES[static_cast<int>(scheme)][i % STANZA] - 'A')];
			// A line that stays may come after those that answer it.
			if (!end.sound)
				for (std::size_t j = i; j < std::min(lines.size(), i - i % STANZA + STANZA) && !end.sound; ++j)
					if (lines[j].kept && SCHEMES[static_cast<int>(scheme)][j % STANZA] == SCHEMES[static_cast<int>(scheme)][i % STANZA])
						end.sound = lines[j].kept;
			if (lines[i].stays || lines[i].places.empty())
				continue;
			const auto words = maker.line(lines[i].places, end.sound ? &*end.sound : nullptr, end.words, lines[i].before);
			if (!end.sound)
				end.sound = words.back().said.back();
			end.words.push_back(words.back());
			for (const auto &word : words)
				for (auto &one : TongueSpelling::of(word))
					verse[i].push_back(std::move(one));
		}
		return verse;
	}
}
