// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/winds/voice/VoiceForwardTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
#include "core/modules/ModuleControls.h"
#include "core/player/Mouth.h"
#include "core/player/MouthAnatomy.hpp"
#include "core/player/speech/Feeling.h"
#include "core/player/speech/Phrasing.h"
#include "core/winds/VocalConstants.hpp"
#include "models/bodies/ExciterType.hpp"
#include "support/stage/HeldNote.h"
#include "support/stage/WordSinger.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		bool expect(bool condition, const char *what)
		{
			std::printf("    [%s] %s\n", condition ? "ok" : "FAIL", what);
			return condition;
		}

		// How long each beat of a consonant that is held lasts, ms: from the ear, 3 dB up and down.
		std::vector<double> beats(int who, const char *consonant, int shape = -1)
		{
			constexpr int NOTES[] = {50, 62, 67};
			constexpr double DEEP = 3.0, WIDE = 0.010, STEP = 0.001; // dB, s, s
			WordSinger singer(who, vocal::Words);
			auto held = syllable({consonant}, {});
			held.before[0].shape = static_cast<std::int8_t>(shape);
			singer.sing(NOTES[who], held);
			singer.hear(1.1);
			std::vector<double> found;
			double low = 1e9, high = -1e9, last = -1.0;
			bool up = true;
			for (double t = 0.3; t < 1.0; t += STEP)
			{
				const double level = singer.level(t, t + WIDE);
				high = std::max(high, level);
				low = std::min(low, level);
				if (up && level < high - DEEP)
				{
					up = false;
					low = level;
				}
				else if (!up && level > low + DEEP)
				{
					up = true;
					high = level;
					if (last >= 0.0)
						found.push_back(1000.0 * (t - last));
					last = t;
				}
			}
			return found;
		}

		bool trills()
		{
			bool ok = true;
			constexpr const char *WHO[] = {"man", "woman", "child"}, *ROLLED[] = {"r", "\xca\x80", "\xca\x99"}, *NAMES[] = {"tip of the tongue", "uvula", "lips"};
			for (int who = 0; who < SINGER_COUNT; ++who)
				for (int i = 0; i < 3; ++i)
				{
					const auto times = beats(who, ROLLED[i]);
					double mean = 0.0, far = 0.0;
					for (double t : times)
						mean += t / times.size();
					for (double t : times)
						far = std::max(far, std::abs(t - mean));
					std::printf("  %s, %s: %zu beats in 0.7 s, %.0f a second, as far as %.0f ms from one another\n", WHO[who], NAMES[i], times.size(), 1000.0 / std::max(1.0, mean), far);
					ok &= expect(times.size() >= 9 && mean > 25.0 && mean < 55.0, "the breath alone makes it beat, as often as people's (18 to 40 a second)") & expect(far > 1.0, "never twice the same");
				}
			for (int who = 0; who < SINGER_COUNT; ++who)
			{
				const auto plain = beats(who, "\xca\x81"), rolled = beats(who, "\xca\x81", 100);
				std::printf("  %s, held French r: %zu beats, %zu at full roll\n", WHO[who], plain.size(), rolled.size());
				ok &= expect(plain.size() < 5 && rolled.size() >= 9, "a held French r has no regular trill until the tongue roll is chosen");
			}
			return ok & expect(beats(1, "l").empty(), "an l does not");
		}

		// The wheel stirs the singer, the key gives the breath.
		bool feels()
		{
			bool ok = true;
			for (const int who : {0, 1})
			{
				HeldNote note;
				note.load("Singer with Words");
				note.set(vocal::SINGER_ID, who);
				note.play(who == 0 ? 50 : 62, 0.6);
				double louder = -100.0, brighter = -100.0;
				bool climbs = true;
				for (const double wheel : {0.0, 0.35, 0.65})
				{
					note.settle(wheel);
					const auto heard = note.hear(0.4);
					const double loud = HeldNote::level(heard), bright = loud + HeldNote::share(heard, 2000.0, 5000.0);
					std::printf("  %s, wheel %.2f: %.1f dB, %.1f dB from 2 to 5 kHz\n", who == 0 ? "man" : "woman", wheel, loud, bright);
					climbs &= loud > louder + 0.5 && bright > brighter + 0.5;
					louder = loud;
					brighter = bright;
				}
				ok &= expect(climbs, "from calm to stirred, it is louder all the way, its highs too");
				note.settle(1.0);
				const double growl = HeldNote::level(note.hear(0.4));
				note.settle(0.0);
				const double calm = HeldNote::level(note.hear(0.4));
				std::printf("    its very top %.1f dB, back at its bottom %.1f dB\n", growl, calm);
				ok &= expect(growl > louder - 4.0 && calm < louder - 3.0, "the top still sings, and the wheel brought back calms it");
			}
			const auto plain = Feeling::of(Feeling::PLAIN), calm = Feeling::of(0.0), fury = Feeling::of(1.0);
			return ok & expect(plain.effort == 0.0 && plain.gap == 1.0 && plain.leak == 0.0 && plain.unlike == 0.0 && plain.rim == 0.0 && plain.vibrato == 1.0 && plain.breath == 1.0, "in a plain mood, the voice is as it was before")
				& expect(calm.gap > 1.0 && calm.leak > 0.0 && calm.rim == 0.0, "calm lets air through") & expect(fury.rim > 0.0 && fury.breath > 1.0, "fury closes the rim of the larynx and pushes");
		}

		double opening(const MouthGesture &g) { return anatomy::JAW.at(g.jaw) + anatomy::LIPS.at(g.lips); }

		MouthGesture sung(int who, const Syllable &word, double feeling, double lead)
		{
			auto network = std::make_unique<OrganNetwork>();
			Diction mouth;
			mouth.start(who, *network);
			const auto felt = Feeling::of(feeling);
			MouthGesture body;
			body.larynx += felt.larynx;
			mouth.hold(body, felt.jaw);
			Utterance words;
			words.begin(mouth, word, lead, SpeechManner{}.ready);
			for (int ms = 0; ms < 600 && mouth.sound() != word.vowels[0].which; ++ms)
				mouth.next({});
			for (int ms = 0; ms < 150; ++ms)
				mouth.next({});
			return Mouth::pouting(mouth.next({}).organs);
		}

		bool gentle()
		{
			const auto re = syllable({"\xca\x81"}, {"\xc9\x99"}), dio = syllable({"d", "j"}, {"o"});
			const auto peu = syllable({"p"}, {"\xc3\xb8"}), peur = syllable({"p"}, {"\xc5\x93"}, {"\xca\x81"});
			bool ok = true;
			for (int who = 0; who < SINGER_COUNT; ++who)
				for (double lead : {Utterance::AT_ONCE, 0.25})
				{
					const auto soft = [&](const Syllable &word) { return sung(who, word, 0.0, lead); };
					const auto relaxed = soft(re), closed = soft(peu), open = soft(peur);
					ok &= relaxed.push < std::min(closed.push, open.push) && opening(closed) < opening(open);
					for (const auto &word : {re, dio})
					{
						const auto neutral = sung(who, word, Feeling::PLAIN, lead), usual = sung(who, word, 0.15, lead), quiet = soft(word);
						// The jaw still rises. Previously this cost both vowels 1.2 mm of opening.
						ok &= quiet.jaw < usual.jaw && usual.jaw < neutral.jaw && quiet.lips > usual.lips && usual.lips > neutral.lips;
						ok &= opening(quiet) > opening(neutral) - 0.01 && opening(usual) > opening(neutral) - 0.01;
						ok &= quiet.push < neutral.push && (word.vowels[0].which != SpokenSounds::find("o") || quiet.push > closed.push);
					}
				}
			return expect(ok, "a softer re or dio relaxes the lips as the jaw rises, keeping the vowel open and the round vowels distinct, live and on the beat");
		}

		bool shapesTheLine()
		{
			bool ok = true;
			for (const int beatsInABar : {3, 4, 7})
			{
				BarClock clock{0.5 * beatsInABar, 2.0, static_cast<double>(beatsInABar)};
				const auto at = [&](double beat) { clock.bars = 2.0 + beat / beatsInABar; return Phrasing::hand(clock); };
				bool lands = true;
				for (int b = 0; b < beatsInABar; ++b)
					lands &= at(b) > at(b + 0.5) + 0.05 && (b == 0 || at(0) > at(b));
				ok &= expect(lands, "the hand falls on every beat of the bar, the first one the hardest");
				double last = at(0.0), jump = 0.0;
				for (int n = 1; n <= 2000; ++n)
				{
					const double now = at(beatsInABar * n / 2000.0);
					jump = std::max(jump, std::abs(now - last));
					last = now;
				}
				ok &= expect(jump < 0.01, "and never jumps");
			}
			BarClock clock{2.0, 3.25, 4.0};
			clock.rest = 1.0;
			const double before = Phrasing::ending(clock);
			clock.rest = 0.0;
			const double over = Phrasing::ending(clock);
			clock.rest = -1.0;
			ok &= expect(before == 0.0 && over == 1.0 && Phrasing::ending(clock) == 0.0, "a sentence falls as it ends, when somebody wrote where that is");
			clock.heard = false;
			return ok & expect(Phrasing::hand(clock) == 0.0, "the music stopped, no hand beats");
		}

		bool saysWhy()
		{
			ControlContext words{}, solo{};
			words.geom = solo.geom = GEOM_VOCAL_TRACT;
			words.exciter = solo.exciter = ExciterVoice;
			words.voiceStyle = vocal::Words;
			solo.voiceStyle = vocal::Solo;
			bool ok = true;
			for (const char *knob : {"loss", "release"})
				ok &= !ModuleControls::view(knob, words).heard && !ModuleControls::view(knob, words).why.empty() && ModuleControls::view(knob, solo).why.empty();
			for (const char *knob : {vocal::FEELING_ID, vocal::PHRASING_ID})
				ok &= ModuleControls::view(knob, words).heard && !ModuleControls::view(knob, solo).heard && !ModuleControls::view(knob, solo).why.empty();
			return expect(ok, "a knob that does nothing while singing words says why");
		}
	}

	bool VoiceForwardTest::run() { return trills() & gentle() & feels() & shapesTheLine() & saysWhy(); }
}
