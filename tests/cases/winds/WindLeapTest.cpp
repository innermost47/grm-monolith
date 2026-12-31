// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/winds/WindLeapTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include "core/tuning/Tuning.h"
#include "core/winds/BreathKnobs.hpp"
#include "core/winds/FluteConstants.hpp"
#include "core/winds/ReedConstants.hpp"
#include "support/reference/TestConstants.hpp"
#include "support/stage/Flutist.h"
#include "support/stage/ReedPlayer.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		using Sound = HeldNote::Sound;

		constexpr double WINDOW = 0.016, HOP = 0.002, PERIODS = 4.0; // s, and of the lower note at least: less does not tell its harmonics apart
		constexpr double LOST = 0.03;	  // s, the most one may hear a note that nobody has played
		constexpr double ARRIVES = 0.12; // s, for the new note to be the one that is heard
		constexpr double DEEPEST = -16.0; // dB, under the softer of the two notes

		struct Leap
		{
			double arrives = 0.0, between = 0.0, dip = 0.0, after = 0.0;
			bool own = true; // it ends on its own note, not on a harmonic of it
		};

		// What is heard on the way: the first note, the next one, or something else between them.
		Leap leap(HeldNote &who, int from, int to, double struck)
		{
			who.play(from, struck);
			who.settle(0.0);
			const double before = HeldNote::level(who.hear(0.1));
			Leap one;
			if (!who.tie(to, struck))
				return {1.0, 1.0, -100.0, 0.0, false};
			const auto x = who.hear(1.2);
			const Sound held(x.end() - static_cast<long>(0.3 * DEFAULT_SAMPLE_RATE), x.end());
			one.after = HeldNote::level(held) - before;
			const double f0 = Tuning::noteFrequency(from), f1 = Tuning::noteFrequency(to);
			for (int n = 2; n <= 3; ++n)
				one.own &= HeldNote::partial(held, n * f1) < 4.0 * HeldNote::partial(held, f1); // some have a second harmonic over the first
			for (int n = 2; n <= 4; ++n)
				one.own &= HeldNote::partial(held, f1 / n) < 0.3 * HeldNote::partial(held, f1);
			const double low = std::min(f0, f1), high = std::max(f0, f1);
			const double window = std::max(WINDOW, PERIODS / low);
			for (double t = 0.0; t < 0.6; t += HOP)
			{
				const auto first = x.begin() + static_cast<long>(t * DEFAULT_SAMPLE_RATE);
				const Sound now(first, first + static_cast<long>(window * DEFAULT_SAMPLE_RATE));
				double old = 0.0, next = 0.0, other = 0.0;
				for (int n = 1; n * f0 < 6.0 * high; ++n)
					old = std::max(old, HeldNote::partial(now, n * f0));
				for (int n = 1; n * f1 < 6.0 * high; ++n)
					next = std::max(next, HeldNote::partial(now, n * f1));
				for (double hz = low * std::exp2(2.0 / 12.0); hz < high * std::exp2(-2.0 / 12.0); hz *= std::exp2(0.5 / 12.0))
				{
					const auto near = [hz](double f) { const double n = std::max(1.0, std::round(hz / f)); return std::abs(std::log2(hz / (n * f))) < 2.0 / 12.0; };
					if (!near(f0) && !near(f1))
						other = std::max(other, HeldNote::partial(now, hz));
				}
				one.between += other > std::max(old, next) ? HOP : 0.0;
				if (HeldNote::partial(now, low) > HeldNote::partial(now, high) == (f0 < f1))
					one.arrives = t;
				one.dip = std::min(one.dip, HeldNote::level(now) - before - std::min(0.0, one.after));
			}
			return one;
		}

		bool fine(const char *name, HeldNote &who, int from, int interval)
		{
			const auto one = leap(who, from, from + interval, 0.7);
			const bool ok = one.arrives < ARRIVES && one.between < LOST && one.dip > DEEPEST && one.own;
			std::printf("  [%s] %-16s %+d: there in %3.0f ms, lost for %2.0f ms, %5.1f dB on the way, %+5.1f after%s\n", ok ? "ok" : "FAIL", name, interval, 1e3 * one.arrives, 1e3 * one.between, one.dip, one.after,
				one.own ? "" : ", another register");
			return ok;
		}
	}

	bool WindLeapTest::run()
	{
		bool ok = true;
		for (int id : {FluteConcert, FluteBansuri, FluteShakuhachi, FluteRecorder, FluteDizi, FluteNey})
			for (int interval : {12, 14, 19, 24, -12, -17, -24})
			{
				Flutist who(id);
				ok &= fine(flutes::SPECS[id].name, who, flutes::SPECS[id].lowest + (interval > 0 ? 3 : 27), interval);
			}
		for (int id : {ReedClarinet, ReedSaxophone, ReedOboe, ReedBassoon})
			for (int interval : {12, 14, 19, -12, -14, -19})
			{
				ReedPlayer who(id);
				ok &= fine(reeds::NAMES[id], who, reeds::SPECS[id].lowest + (interval > 0 ? 3 : 22), interval);
			}
		return ok;
	}
}
