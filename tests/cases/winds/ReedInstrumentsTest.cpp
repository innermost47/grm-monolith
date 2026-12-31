// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/winds/ReedInstrumentsTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "core/tuning/Tuning.h"
#include "core/winds/BreathKnobs.hpp"
#include "core/winds/ReedConstants.hpp"
#include "core/winds/ReedKnobs.hpp"
#include "support/measure/PitchDetector.h"
#include "support/reference/TestConstants.hpp"
#include "support/stage/ReedPlayer.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		using Sound = HeldNote::Sound;

		constexpr int ABOVE_LOWEST = 7; // the note most scenes hold
		constexpr double OUT_OF_TUNE = 30.0; // cents: what a player's lips put right without thinking
		constexpr double LOUDEST = 30.0; // dB, of a module alone: a hard note of any of them is near 15
		constexpr double SHARP_WHEN_BLOWN = 20.0; // cents more, struck at the hardest: a reed pressed shut is stiffer, and every one of them rises

		bool check(bool condition, const char *what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what);
			return condition;
		}

		int middle(int id) { return reeds::SPECS[id].lowest + ABOVE_LOWEST; }
		double hz(int key) { return Tuning::noteFrequency(key); }
		double cents(const Sound &x, int key) { return 1200.0 * std::log2(PitchDetector::detect(x, DEFAULT_SAMPLE_RATE, hz(key)) / hz(key)); }
		double part(const Sound &x, int key, int n) { return 20.0 * std::log10(HeldNote::partial(x, n * hz(key)) + 1e-9); }

		// Over an octave and a half from its lowest note, soft, usual and hard.
		bool inTune()
		{
			bool ok = true;
			for (int id = ReedPlain + 1; id < ReedCount; ++id)
			{
				double worst = 0.0, slowest = 0.0;
				int worstKey = 0;
				for (int up : {2, 5, 9, 13, 18})
					for (double velocity : {0.3, 0.6, 0.95})
					{
						const int key = reeds::SPECS[id].lowest + up;
						ReedPlayer who(id);
						who.play(key, velocity);
						who.hear(0.1);
						const double early = HeldNote::level(who.hear(0.1));
						who.hear(0.3);
						const auto held = who.hear(0.25);
						const double off = std::abs(cents(held, key)) - (velocity > 0.9 ? SHARP_WHEN_BLOWN : 0.0);
						if (off > worst)
						{
							worst = off;
							worstKey = up;
						}
						slowest = std::max(slowest, HeldNote::level(held) - early);
						ok &= HeldNote::level(held) > -60.0;
					}
				std::printf("  %-16s %4.1f cents at worst (+%d), %4.1f dB to go after 0.15 s\n", reeds::NAMES[id], worst, worstKey, slowest);
				ok &= worst < OUT_OF_TUNE && slowest < 12.0;
			}
			return check(ok, "every one of them speaks, in tune");
		}

		Sound held(ReedPlayer &who, int key, double velocity)
		{
			who.play(key, velocity);
			who.hear(0.5);
			return who.hear(0.3);
		}

		// A cylinder has the odd harmonics, a cone all of them, and a heavy reed keeps the highs for itself.
		bool eachItsColour()
		{
			const auto sound = [](int id) { ReedPlayer who(id); return held(who, middle(id), 0.6); };
			const auto clarinet = sound(ReedClarinet), saxophone = sound(ReedSaxophone), duduk = sound(ReedDuduk);
			const double odd = part(clarinet, middle(ReedClarinet), 3) - part(clarinet, middle(ReedClarinet), 2);
			const double even = part(saxophone, middle(ReedSaxophone), 2) - part(saxophone, middle(ReedSaxophone), 1);
			const double darkness = HeldNote::share(duduk, 2000.0, 16000.0), brightness = HeldNote::share(clarinet, 2000.0, 16000.0);
			std::printf("  clarinet: third over second %+.1f dB; saxophone: second over first %+.1f dB; over 2 kHz: duduk %.1f dB, clarinet %.1f dB\n", odd, even, darkness, brightness);
			bool ok = check(odd > 10.0, "a clarinet has the odd harmonics of its cylinder");
			ok &= check(even > -20.0, "a saxophone has all of those of its cone");
			return ok & check(darkness < brightness - 4.0, "a duduk is dark");
		}

		// The hand, the wheel and the breath controller, and the lips under the pitch wheel.
		bool answersTheHand()
		{
			bool ok = true;
			for (int id : {ReedClarinet, ReedDuduk, ReedSaxophone, ReedOboe})
			{
				const int key = middle(id);
				ReedPlayer who(id);
				who.play(key, 0.4);
				const double soft = HeldNote::level(who.settle(0.0)), pushed = HeldNote::level(who.settle(1.0)), calm = HeldNote::level(who.settle(0.0));
				ReedPlayer lips(id);
				lips.set(flutes::PITCH_WHEEL_ID, 1.0);
				lips.play(key, 0.6);
				const double usual = cents(lips.settle(0.0), key);
				lips.hand().wheel = 1.0;
				const double bitten = cents(lips.settle(0.0), key);
				lips.hand().wheel = -1.0;
				const double loose = cents(lips.settle(0.0), key);
				std::printf("  %-16s wheel %+.1f dB, back %+.1f dB; lips %+.0f, %+.0f cents\n", reeds::NAMES[id], pushed - soft, calm - soft, bitten - usual, loose - usual);
				ok &= pushed > soft + 2.0 && std::abs(calm - soft) < 2.0 && bitten > usual + 2.0 && loose < usual - 2.0; // on a cone, a bite changes the colour more than the note
			}
			return check(ok, "the wheel blows, the lips bend");
		}

		bool everyKnobIsHeard()
		{
			bool ok = true;
			for (const auto &knob : reeds::REED)
			{
				Sound two[2];
				for (int end : {0, 1})
				{
					ReedPlayer who(ReedClarinet);
					const double usual = reeds::SPECS[ReedClarinet].reed.*knob.value * knob.shown;
					who.set(knob.id, std::clamp(usual * (end == 0 ? 0.6 : 1.7), static_cast<double>(knob.least), static_cast<double>(knob.most)));
					who.play(middle(ReedClarinet), 0.6);
					two[end] = who.hear(0.4);
				}
				double apart = 0.0, all = 0.0;
				for (std::size_t i = 0; i < two[0].size(); ++i)
				{
					apart += (two[0][i] - two[1][i]) * (two[0][i] - two[1][i]);
					all += two[0][i] * two[0][i];
				}
				std::printf("  %-16s changes %.0f %% of the sound\n", knob.name, 100.0 * std::sqrt(apart / (all + 1e-30)));
				ok &= apart > 0.0025 * all;
			}
			return check(ok, "every knob of the reed is heard");
		}

		// Two tied keys, in one breath: the second is there, in tune, and nothing stopped.
		bool tiesItsNotes()
		{
			bool ok = true;
			for (int id : {ReedClarinet, ReedDuduk, ReedSaxophone, ReedShehnai})
			{
				ReedPlayer who(id);
				who.set(flutes::SLIDE.id, 60.0);
				who.play(middle(id), 0.6);
				who.hear(0.5);
				ok &= who.tie(middle(id) + 3, 0.6);
				who.hear(0.6);
				const double off = cents(who.hear(0.25), middle(id) + 3);
				std::printf("  %-16s tied to the next: %+.0f cents\n", reeds::NAMES[id], off);
				ok &= std::abs(off) < OUT_OF_TUNE;
			}
			return check(ok, "the fingers tie two notes");
		}

		// What nobody would carve: it may be silent, never wild.
		bool edgesHold()
		{
			bool ok = true;
			for (int id : {ReedClarinet, ReedDuduk, ReedOboe, ReedBassoon})
				for (int key : {12, 24, 96, 120})
					for (int end : {0, 1})
					{
						ReedPlayer who(id);
						for (const auto &knob : reeds::REED)
							who.set(knob.id, end == 0 ? knob.least : knob.most);
						const auto x = held(who, key, 1.0);
						const double most = HeldNote::level(x);
						if (!std::isfinite(most) || most > LOUDEST)
							std::printf("  %-16s key %d, knobs at their %s: %.1f dB\n", reeds::NAMES[id], key, end == 0 ? "least" : "most", most);
						ok &= std::isfinite(most) && most < LOUDEST;
					}
			return check(ok, "at the ends of every knob, it stays a sound");
		}
	}

	bool ReedInstrumentsTest::run()
	{
		bool ok = inTune();
		ok &= eachItsColour();
		ok &= answersTheHand();
		ok &= everyKnobIsHeard();
		ok &= tiesItsNotes();
		return ok & edgesHold();
	}
}
