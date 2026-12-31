// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/winds/ReedBrightnessTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "core/tuning/Tuning.h"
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

		constexpr double BRIGHTER = 3.0;   // dB, the least between 1 and 4 kHz, next to the whole sound
		constexpr double AS_LOUD = 3.5;	   // dB, the most the whole sound may change, with what the harmonics bring: a brightness, not a swell
		constexpr double SAME_NOTE = 15.0; // cents

		struct Heard
		{
			double level = 0.0, bright = 0.0, cents = 0.0;
		};

		Heard hear(int id, double wheel)
		{
			const int key = reeds::SPECS[id].lowest + 9;
			const double f0 = Tuning::noteFrequency(key);
			ReedPlayer who(id);
			who.set(reeds::WHEEL_ID, reeds::Brightness);
			who.play(key, 0.6);
			const auto x = who.settle(wheel);
			return {HeldNote::level(x), HeldNote::share(x, 1000.0, 4000.0), 1200.0 * std::log2(PitchDetector::detect(x, DEFAULT_SAMPLE_RATE, f0) / f0)};
		}
	}

	bool ReedBrightnessTest::run()
	{
		bool ok = true;
		for (int id = ReedPlain + 1; id < ReedCount; ++id)
		{
			if (id == ReedCrumhorn) // its reed stands in a cap, out of reach of the lips
				continue;
			const auto low = hear(id, 0.0), half = hear(id, 0.5), high = hear(id, 1.0);
			const bool fine = high.bright - low.bright > BRIGHTER && half.bright > low.bright && std::abs(high.level - low.level) < AS_LOUD && std::abs(high.cents - low.cents) < SAME_NOTE;
			ok &= fine;
			std::printf("  [%s] %-16s 1 to 4 kHz %+5.1f dB halfway, %+5.1f at the top; %+4.1f dB louder, %+3.0f cents\n", fine ? "ok" : "FAIL", reeds::NAMES[id], half.bright - low.bright, high.bright - low.bright,
				high.level - low.level, high.cents - low.cents);
		}
		return ok;
	}
}
