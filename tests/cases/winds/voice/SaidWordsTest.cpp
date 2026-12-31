// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/winds/voice/SaidWordsTest.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <future>
#include <initializer_list>
#include <memory>
#include <string>
#include <vector>
#include "core/engine/ModularVoice.h"
#include "core/player/speech/SpokenSounds.h"
#include "core/winds/VocalSolver.h"
#include "support/measure/AllocationTracker.h"
#include "support/measure/PitchDetector.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		constexpr double RATE = 48000.0;
		constexpr const char *PEOPLE[] = {"man", "woman", "child"};
		constexpr int NOTES[] = {50, 62, 67};
		constexpr double LOUDER = 6.0;		 // dB, at most between this style and the others: they are the same people
		constexpr double IN_TUNE = 25.0;	 // cents, on a held note, vibrato aside
		constexpr double LATE = 0.004;		 // s, from a beat to its vowel: the clock of the mouth ticks each millisecond, the hand each 32 samples
		constexpr double WEAKER = 6.0;		 // dB, how much less than usual the vowel may be 0.2 s after a consonant

		Syllable syllable(std::initializer_list<const char *> before, std::initializer_list<const char *> vowels, std::initializer_list<const char *> after = {})
		{
			Syllable s;
			const auto fill = [](Syllable::Group &group, std::initializer_list<const char *> symbols)
			{
				std::size_t i = 0;
				for (const char *symbol : symbols)
					group[i++].which = static_cast<std::int8_t>(SpokenSounds::find(symbol));
			};
			fill(s.before, before);
			fill(s.vowels, vowels);
			fill(s.after, after);
			return s;
		}

		class Singer
		{
		public:
			Singer(int who, vocal::Style style) : model(std::make_unique<Model>()), voice(std::make_unique<ModularVoice>())
			{
				for (auto &module : model->modules)
					module.geom = GEOM_OFF;
				auto &body = model->modules[0];
				body.geom = GEOM_VOCAL_TRACT;
				body.exciter = ExciterVoice;
				body.outMix = 1.0;
				body.vocal = VocalSolver::solve(style, 1);
				body.singer = who;
				body.size = vocal::TRACT_LENGTHS[who];
				voice->arm(*model, RATE);
			}
			void sing(int note, const Syllable &words, double lead = Utterance::AT_ONCE)
			{
				voice->triggerModule(0, note, 0.8, *model, RATE);
				voice->say(0, words, lead);
			}
			void slide(int note, const Syllable &words, double lead = Utterance::AT_ONCE)
			{
				voice->glideModule(*model, 0, note);
				voice->say(0, words, lead);
			}
			void leave() { voice->releaseModule(0); }
			void hear(double seconds)
			{
				for (int i = static_cast<int>(seconds * RATE); i > 0; --i)
				{
					voice->tick(*model);
					heard.push_back(voice->getModuleOutput(0));
				}
			}
			double now() const { return static_cast<double>(heard.size()) / RATE; }
			const Speaker *speaker() const { return voice->speaker(0); }
			bool sounds() const { return voice->isActive(); }
			std::vector<double> part(double from, double to) const
			{
				const auto at = [this](double t) { return heard.begin() + static_cast<std::ptrdiff_t>(std::min<double>(t * RATE, static_cast<double>(heard.size()))); };
				return {at(from), at(to)};
			}
			double level(double from, double to) const // dB
			{
				double sum = 1e-20;
				const auto some = part(from, to);
				for (double x : some)
					sum += x * x / static_cast<double>(some.size());
				return 10.0 * std::log10(sum);
			}
			double crest() const
			{
				double most = 0.0;
				for (double x : heard)
					most = std::max(most, std::isfinite(x) ? std::abs(x) : 1e9);
				return most;
			}

		private:
			std::unique_ptr<Model> model;
			std::unique_ptr<ModularVoice> voice;
			std::vector<double> heard;
		};

		bool held(int who)
		{
			const auto one = [who](vocal::Style style)
			{
				Singer singer(who, style);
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
			const bool ok = std::abs(louder) < LOUDER && std::abs(off) < IN_TUNE;
			std::printf("  %-5s a held note: %+.1f dB against a solo voice, %+.0f cents%s\n", PEOPLE[who], louder, off, ok ? "" : "  FAR");
			return ok;
		}

		bool said(int who)
		{
			Singer singer(who, vocal::Words);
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
			Singer plain(who, vocal::Words);
			plain.sing(NOTES[who], syllable({}, {"a"}));
			plain.hear(0.6);
			const double usual = plain.level(0.4, 0.6);
			bool ok = true;
			double weakest = 0.0, loudest = 0.0;
			int which = 0, tried = 0;
			Singer singer(who, vocal::Words);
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

		bool nothingAllocated()
		{
			Singer singer(0, vocal::Words);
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
