// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/winds/voice/ClearWordsTest.h"
#include <algorithm>
#include <cstdio>
#include <future>
#include <iterator>
#include <string>
#include <utility>
#include <vector>
#include "support/stage/WordSinger.hpp"

namespace grmtest
{
	namespace
	{
		constexpr const char *PEOPLE[] = {"man", "woman", "child"};
		constexpr double EACH = 0.45, FROM = 0.2, TO = 0.32; // s: of a syllable, and where its vowel is heard once it is settled
		constexpr double WEAKER = 4.0;						 // dB: what a resonance that passes a harmonic may do; the dull beat took 8 to 20
		constexpr double SHUT = 0.05;						 // of the widest soft palate: the nose is not heard under that
		constexpr int NOTES[3][4] = {{38, 43, 47, 55}, {50, 55, 59, 62}, {55, 60, 62, 64}};
		constexpr double VELOCITIES[] = {0.2, 0.5, 1.0};
		// Two open mouths, where the folds of low notes went dull, and the one whose first resonance is so low that soft notes went out under it.
		constexpr const char *VOWELS[] = {"a", "\xc3\xa6", "u"};
		constexpr const char *CONSONANTS[] = {"b", "\xc9\xa1", "k", "t", "s", "m"};

		struct Verdict
		{
			bool ok = true;
			std::string told;
		};

		// The same vowel alone, then after each consonant, tied: how much of it is left.
		Verdict strong(int who, int note, double velocity, const char *vowel)
		{
			Verdict all;
			WordSinger singer(who, vocal::Words);
			singer.sing(note, syllable({}, {vowel}), Utterance::AT_ONCE, velocity);
			singer.hear(EACH);
			std::vector<double> levels{singer.level(FROM, TO)};
			for (const char *consonant : CONSONANTS)
			{
				const double beat = singer.now() + EACH * 0.3;
				singer.slide(note, syllable({consonant}, {vowel}), EACH * 0.3);
				singer.hear(EACH * 1.3);
				levels.push_back(singer.level(beat + FROM, beat + TO));
			}
			const double most = *std::max_element(levels.begin(), levels.end());
			for (std::size_t i = 0; i < levels.size(); ++i)
				if (!(levels[i] > most - WEAKER))
				{
					all.ok = false;
					char line[120];
					std::snprintf(line, sizeof line, "    %s, note %d, velocity %.1f: %s %s%s is %.1f dB weaker\n", PEOPLE[who], note, velocity, vowel, i == 0 ? "alone" : "after ",
						i == 0 ? "" : CONSONANTS[i - 1], most - levels[i]);
					all.told += line;
				}
			return all;
		}

		// A soft note held for long, where a voice is the most fragile, neither fades nor trembles, once the folds have let go of their first grip (1 s).
		bool lasting(int who, int note)
		{
			WordSinger singer(who, vocal::Words);
			singer.sing(note, syllable({"b"}, {"u"}), Utterance::AT_ONCE, 0.2);
			singer.hear(5.0);
			double least = 1e9, most = -1e9;
			for (double t = 1.5; t < 4.9; t += 0.2)
			{
				const double level = singer.level(t, t + 0.2);
				least = std::min(least, level);
				most = std::max(most, level);
			}
			const bool ok = most - least < WEAKER;
			std::printf("  %-5s a soft u held for 5 s on note %d: %.1f dB, settled, between its weakest and its loudest%s\n", PEOPLE[who], note, most - least, ok ? "" : "  FADES");
			return ok;
		}

		double palate(const Syllable &words)
		{
			WordSinger singer(0, vocal::Words);
			singer.sing(50, words);
			singer.hear(0.5);
			return singer.speaker() == nullptr ? -1.0 : singer.speaker()->stands().velum;
		}

		bool noses()
		{
			bool ok = true;
			int shut = 0, open = 0;
			for (int i = 0; i < SpokenSounds::count(); ++i)
			{
				const auto &sound = SpokenSounds::at(i);
				if (!sound.vowel)
					continue;
				const double lowered = palate(syllable({"t"}, {sound.symbol}));
				const bool right = lowered >= 0.0 && (sound.nose ? lowered > 0.3 : lowered < SHUT);
				if (!right)
					std::printf("    the nose on %s: %.2f\n", sound.symbol, lowered);
				ok &= right;
				++(sound.nose ? open : shut);
			}
			std::printf("  the nose: shut on %d vowels, open on the %d nasal ones%s\n", shut, open, ok ? "" : "  NO");
			return ok;
		}
	}

	bool ClearWordsTest::run()
	{
		bool ok = noses();
		for (const auto [who, note] : {std::pair{1, 60}, std::pair{1, 62}, std::pair{2, 62}, std::pair{2, 64}})
			ok &= lasting(who, note);
		for (int who = 0; who < 3; ++who)
		{
			std::vector<std::future<Verdict>> all;
			for (const int note : NOTES[who])
				all.push_back(std::async(std::launch::async, [who, note]
				{
					Verdict whole;
					for (const double velocity : VELOCITIES)
					{
						for (const char *vowel : VOWELS)
						{
							const auto one = strong(who, note, velocity, vowel);
							whole.ok &= one.ok;
							whole.told += one.told;
						}
					}
					return whole;
				}));
			bool each = true;
			for (auto &one : all)
			{
				const auto verdict = one.get();
				each &= verdict.ok;
				std::fputs(verdict.told.c_str(), stdout);
			}
			std::printf("  %-5s %zu vowels after %zu consonants, 4 notes, 3 velocities: %s\n", PEOPLE[who], std::size(VOWELS), std::size(CONSONANTS), each ? "as strong as alone" : "DULL");
			ok &= each;
		}
		return ok;
	}
}
