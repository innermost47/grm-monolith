// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/winds/voice/SaidWordsTest.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <future>
#include <memory>
#include <string>
#include <vector>
#include "core/engine/ModularVoice.h"
#include "core/player/speech/SpokenSounds.h"
#include "core/winds/VocalSolver.h"
#include "support/measure/AllocationTracker.h"
#include "support/measure/ExactSpectrum.h"
#include "support/measure/PitchDetector.h"
#include "support/stage/WordSinger.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		constexpr double RATE = WordSinger::RATE;
		constexpr const char *PEOPLE[] = {"man", "woman", "child"};
		constexpr int NOTES[] = {50, 62, 67};
		// dB, at most between this style and a solo voice: they are the same people. Louder than weaker, since the folds of whoever says words shut
		// faster (Throat::SPOKEN): that alone gives 4 to 5 dB more on the same breath, to a child as to a man.
		constexpr double LOUDER = 11.0, SOFTER = 6.0;
		constexpr double IN_TUNE = 25.0;	 // cents, on a held note, vibrato aside
		constexpr double LATE = 0.004;		 // s, from a beat to its vowel: the clock of the mouth ticks each millisecond, the hand each 32 samples
		constexpr double WEAKER = 6.0;		 // dB, how much less than usual the vowel may be 0.2 s after a consonant

		bool held(int who)
		{
			const auto one = [who](vocal::Style style)
			{
				WordSinger singer(who, style);
				singer.sing(NOTES[who], {});
				singer.hear(1.2);
				return singer;
			};
			const auto words = one(vocal::Words), solo = one(vocal::Solo);
			const double louder = words.level(0.6, 1.2) - solo.level(0.6, 1.2), hz = 440.0 * std::pow(2.0, (NOTES[who] - 69) / 12.0);
			double off = 0.0; // over a whole vibrato
			constexpr int LOOKS = 9;
			for (int i = 0; i < LOOKS; ++i)
				off += 1200.0 * std::log2(PitchDetector::detect(words.part(0.75 + 0.02 * i, 0.81 + 0.02 * i), RATE, hz) / hz) / LOOKS;
			const bool ok = louder < LOUDER && louder > -SOFTER && std::abs(off) < IN_TUNE;
			std::printf("  %-5s a held note: %+.1f dB against a solo voice, %+.0f cents%s\n", PEOPLE[who], louder, off, ok ? "" : "  FAR");
			return ok;
		}

		bool said(int who)
		{
			WordSinger singer(who, vocal::Words);
			const auto ma = syllable({"m"}, {"a"}, {"s"}), ti = syllable({"t"}, {"i"});
			singer.sing(NOTES[who], ma, 0.25);
			const int a = SpokenSounds::find("a"), i = SpokenSounds::find("i");
			double lips = 0.0, vowel = -1.0;
			while (singer.now() < 0.6)
			{
				singer.hear(0.001);
				const auto *speaker = singer.speaker();
				if (speaker == nullptr)
					return false;
				lips = std::max(lips, speaker->does().strokes[ShutLips].amount);
				if (vowel < 0.0 && speaker->says().sound() == a)
					vowel = singer.now();
			}
			const bool shut = lips > 0.99, onTime = std::abs(vowel - 0.25) < LATE;
			// The next word, tied to it: first the end of this one, then its own beginning, and the vowel on its beat.
			const double beat = singer.now() + 0.35;
			singer.slide(NOTES[who] + 2, ti, 0.35);
			bool hissed = false;
			double second = -1.0;
			while (singer.now() < 1.4)
			{
				singer.hear(0.001);
				const int sound = singer.speaker()->says().sound();
				hissed |= sound == SpokenSounds::find("s");
				if (second < 0.0 && sound == i)
					second = singer.now();
			}
			const bool next = hissed && std::abs(second - beat) < LATE;
			singer.slide(NOTES[who], ma);
			singer.hear(0.5);
			singer.leave();
			const double left = singer.now();
			singer.hear(0.12);
			const bool ends = singer.speaker() != nullptr && singer.speaker()->says().sound() == SpokenSounds::find("s");
			singer.hear(1.5);
			const double after = singer.level(left + 1.2, left + 1.6), before = singer.level(left - 0.2, left);
			const bool stops = after < before - 60.0;
			std::printf("  %-5s \"mas\": lips %s, vowel at %.3f s; \"ti\" %.0f ms off its beat; the end %s, then %.0f dB lower\n", PEOPLE[who], shut ? "shut" : "OPEN", vowel,
				1000.0 * (second - beat), ends ? "said" : "NOT SAID", before - after);
			return shut && onTime && next && ends && stops;
		}

		// After each consonant of the table, live, the voice comes back.
		bool everyConsonant(int who, std::string &told)
		{
			WordSinger plain(who, vocal::Words);
			plain.sing(NOTES[who], syllable({}, {"a"}));
			plain.hear(0.6);
			const double usual = plain.level(0.4, 0.6);
			bool ok = true;
			double weakest = 0.0, loudest = 0.0;
			int which = 0, tried = 0;
			WordSinger singer(who, vocal::Words);
			singer.sing(NOTES[who], syllable({}, {"a"}));
			for (int c = 0; c < SpokenSounds::count(); ++c)
			{
				if (SpokenSounds::at(c).vowel)
					continue;
				auto one = syllable({}, {"a"});
				one.before[0].which = static_cast<std::int8_t>(c);
				singer.slide(NOTES[who], one);
				singer.hear(Utterance::before(one) + 0.2);
				const double left = singer.level(singer.now() - 0.05, singer.now()) - usual;
				if (left < weakest)
					which = c;
				weakest = std::min(weakest, left);
				if (!(left > -WEAKER))
				{
					ok = false;
					told += std::string("    ") + PEOPLE[who] + " after " + SpokenSounds::at(c).symbol + ": " + std::to_string(left) + " dB\n";
				}
				++tried;
			}
			loudest = 20.0 * std::log10(singer.crest() / plain.crest());
			char line[200];
			std::snprintf(line, sizeof line, "  %-5s %d consonants then a: at worst %.1f dB (after %s), the loudest burst %+.1f dB over the vowel\n", PEOPLE[who], tried, weakest,
				SpokenSounds::at(which).symbol, loudest);
			told += line;
			return ok && loudest < 12.0;
		}

		// Compare equal 60 ms windows at the fundamental and its first two overtones. A residual hiss is not a vowel.
		double voicedLevel(const WordSinger &singer, int note, double from)
		{
			auto samples = singer.part(from, from + 0.06);
			const double hz = 440.0 * std::exp2((note - 69) / 12.0);
			for (std::size_t i = 0; i < samples.size(); ++i)
				samples[i] *= 1.0 - std::cos(2.0 * instrument::PI * i / samples.size());
			const auto bins = ExactSpectrum::power(samples);
			double power = 1e-20;
			for (std::size_t i = 1; i < bins.size() && i * RATE < 3.3 * hz * samples.size(); ++i)
			{
				const double harmonic = i * RATE / (samples.size() * hz);
				const double nearest = std::round(harmonic);
				if (nearest >= 1.0 && std::abs(harmonic - nearest) <= 0.08 * nearest + RATE / (samples.size() * hz))
					power += bins[i];
			}
			return 10.0 * std::log10(power / (samples.size() * samples.size()));
		}

		// No vowel follows the last constriction. The residual pressure must not start another tone as the mouth opens.
		bool endings(int who)
		{
			const int key[] = {50, 67, 72};
			bool ok = true;
			for (const auto &word : {syllable({"n"}, {"\xc9\x9b"}, {"t", "\xca\x81"}), syllable({"d"}, {"\xc9\x91\xcc\x83"}, {"s"})})
			{
				WordSinger singer(who, vocal::Words);
				singer.sing(key[who], word);
				singer.hear(0.55);
				const double vowel = singer.level(0.35, 0.53), end = singer.now() + Utterance::after(word);
				singer.leave();
				singer.hear(0.45);
				const double tail = singer.level(end + 0.025, end + 0.085);
				const double drop = voicedLevel(singer, key[who], 0.40) - voicedLevel(singer, key[who], end + 0.025);
				const double last = singer.level(end - 0.06, end);
				std::printf("  %s final %s: vowel %.1f, end %.1f, after %.1f dB, harmonics down %.1f dB\n", PEOPLE[who], SpokenSounds::at(word.after[0].which).symbol, vowel, last, tail, drop);
				ok &= vowel > -60.0 && last > vowel - 42.0 && drop > 22.0;
			}
			return ok;
		}

		// What reaches the listener before the vowel: the high jet, where it is centred, and the low voice behind it.
		struct Attack { double at, jet, centre, voice, vowel; };

		Attack attack(int who, const char *symbol, int shape = -1, double ready = SpeechManner{}.ready)
		{
			WordSinger singer(who, vocal::Words);
			singer.manner().ready = ready;
			auto word = syllable({symbol}, {"a"});
			word.before[0].shape = static_cast<std::int8_t>(shape);
			singer.sing(NOTES[who], word);
			const int a = SpokenSounds::find("a");
			while (singer.now() < 0.2 && (singer.speaker() == nullptr || singer.speaker()->says().sound() != a))
				singer.hear(0.001);
			const double at = singer.now();
			singer.hear(0.36);
			const bool stop = *symbol == 'p';
			auto samples = singer.part(std::max(0.0, at - (stop ? 0.032 : 0.05)), at + (stop ? 0.006 : 0.0));
			const double n = static_cast<double>(samples.size());
			for (std::size_t i = 0; i < samples.size(); ++i)
				samples[i] *= 1.0 - std::cos(2.0 * instrument::PI * i / n);
			const auto bins = ExactSpectrum::power(samples);
			double voice = 1e-20, jet = 1e-20, centre = 0.0;
			for (std::size_t i = 1; i < bins.size(); ++i)
			{
				const double hz = i * RATE / n;
				if (hz < 1200.0)
					voice += bins[i];
				if (hz > 3000.0 && hz < 14000.0)
				{
					jet += bins[i];
					centre += hz * bins[i];
				}
			}
			const double vowel = singer.level(at + 0.18, at + 0.32);
			const auto relative = [&](double power) { return 10.0 * std::log10(power / (n * n)) - vowel; };
			std::printf("  %s %s: %.0f ms, jet %.1f, centre %.0f, voice %.1f, vowel %.1f\n", PEOPLE[who], symbol, 1000.0 * at, relative(jet), centre / jet, relative(voice), vowel);
			return {at, relative(jet), centre / jet, relative(voice), vowel};
		}

		bool attacks(int who)
		{
			const auto f = attack(who, "f"), v = attack(who, "v"), p = attack(who, "p");
			const auto s = attack(who, "s"), sh = attack(who, "\xca\x83"), shifted = attack(who, "s", 100);
			const auto waiting = attack(who, "p", -1, 0.0);
			// Regression bounds relative to the following vowel. Before the lip gesture the burst fell 49 to 55 dB below it.
			const bool lips = f.jet > -25.0 && p.jet > -43.0 && v.voice > -16.0 && v.voice > f.voice + 12.0;
			const bool timing = p.at < waiting.at && p.at < 0.1 && f.at < 0.1 && v.at < 0.1;
			const bool contrast = s.centre > sh.centre + 1000.0 && std::abs(shifted.centre - sh.centre) < 100.0;
			return lips && timing && contrast && std::min({f.vowel, v.vowel, p.vowel, s.vowel, sh.vowel}) > -60.0;
		}

		bool nothingAllocated()
		{
			WordSinger singer(0, vocal::Words);
			singer.sing(50, {});
			auto voice = std::make_unique<ModularVoice>();
			auto model = std::make_unique<Model>();
			model->modules[0].geom = GEOM_VOCAL_TRACT;
			model->modules[0].exciter = ExciterVoice;
			model->modules[0].vocal = VocalSolver::solve(vocal::Words, 1);
			model->modules[1].geom = GEOM_OFF;
			voice->arm(*model, RATE);
			const auto words = syllable({"s", "t", "r"}, {"a", "i"}, {"n", "d"});
			AllocationTracker::begin();
			const auto begins = std::chrono::steady_clock::now();
			for (int turn = 0; turn < 4; ++turn)
			{
				voice->triggerModule(0, 50 + turn, 0.8, *model, RATE);
				voice->say(0, words);
				for (int i = 0; i < 24000; ++i)
				{
					if (i == 18000)
						voice->releaseModule(0);
					voice->tick(*model);
				}
			}
			const double cost = std::chrono::duration<double>(std::chrono::steady_clock::now() - begins).count() / 2.0;
			const auto allocated = AllocationTracker::end();
			std::printf("  %zu allocations; %.2f s of one core for a second of voice\n", allocated, cost);
			return allocated == 0;
		}
	}

	bool SaidWordsTest::run()
	{
		bool ok = nothingAllocated();
		for (int who = 0; who < 3; ++who)
		{
			ok &= held(who);
			ok &= said(who);
			ok &= endings(who);
			ok &= attacks(who);
		}
		std::string told[3];
		std::future<bool> all[3];
		for (int who = 0; who < 3; ++who)
			all[who] = std::async(std::launch::async, everyConsonant, who, std::ref(told[who]));
		for (int who = 0; who < 3; ++who)
		{
			ok &= all[who].get();
			std::fputs(told[who].c_str(), stdout);
		}
		return ok;
	}
}
