// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/winds/HarmonicFluteTest.h"
#include <cmath>
#include <cstdio>
#include "core/tuning/Tuning.h"
#include "core/winds/BreathKnobs.hpp"
#include "support/measure/PitchDetector.h"
#include "support/reference/TestConstants.hpp"
#include "support/stage/HeldNote.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		constexpr double OUT_OF_TUNE = 45.0; // cents: the harmonics of a real pipe are not exact, and the breath moves them
		constexpr double LOW_G = 43, LOW_C = 60; // Fujara, Koncovka

		bool check(bool condition, const char *what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what);
			return condition;
		}

		double off(const HeldNote::Sound &x, double hz) { return 1200.0 * std::log2(PitchDetector::detect(x, DEFAULT_SAMPLE_RATE, hz) / hz); }

		struct Asked
		{
			int above, harmonic; // semitones over the note of the pipe
		};

		// Whatever the key, the note is the harmonic beside it.
		bool climbs(const char *preset, double lowest, std::initializer_list<Asked> keys, bool stopped = false)
		{
			bool ok = true;
			for (const auto &[above, harmonic] : keys)
				for (double velocity : {0.4, 0.7, 1.0})
				{
					HeldNote who;
					who.load(preset);
					if (stopped)
					{
						who.set("geom", GEOM_CLOSED_TUBE);
						who.set("pickup", PARAM_POSITION_MAX);
					}
					who.set("breathing", EndlessBreath);
					who.set(flutes::VIBRATO_ID, 0.0);
					who.play(static_cast<int>(lowest) + above, velocity);
					who.hear(0.7);
					const auto x = who.hear(0.3);
					const double hz = harmonic * Tuning::noteFrequency(static_cast<int>(lowest) - (stopped ? 12 : 0)), cents = off(x, hz);
					std::printf("  %-9s +%-2d at %.1f: harmonic %d, %+4.0f cents, %.0f dB\n", preset, above, velocity, harmonic, cents, HeldNote::level(x));
					ok &= std::abs(cents) < OUT_OF_TUNE && HeldNote::level(x) > -60.0;
				}
			return ok;
		}

		bool tiesHarmonics()
		{
			HeldNote who;
			who.load("Koncovka");
			who.set("breathing", EndlessBreath);
			who.set(flutes::VIBRATO_ID, 0.0);
			who.play(72, 0.6);
			who.hear(0.6);
			const bool tied = who.tie(79, 0.6);
			who.hear(0.7);
			const double up = off(who.hear(0.3), 3 * Tuning::noteFrequency(60));
			who.tie(72, 0.6);
			who.hear(0.7);
			const double back = off(who.hear(0.3), 2 * Tuning::noteFrequency(60));
			std::printf("  tied: %+.0f cents on the third harmonic, %+.0f back on the second\n", up, back);
			return check(tied && std::abs(up) < OUT_OF_TUNE && std::abs(back) < OUT_OF_TUNE, "in one breath, from a harmonic to the next and back");
		}
	}

	bool HarmonicFluteTest::run()
	{
		bool ok = check(climbs("Koncovka", LOW_C, {{-7, 1}, {0, 1}, {12, 2}, {14, 2}, {19, 3}, {24, 4}, {28, 5}}), "an open pipe has them all");
		ok &= check(climbs("Fujara", LOW_G, {{0, 1}, {12, 2}, {19, 3}, {24, 4}, {28, 5}, {31, 6}}), "a long one too");
		ok &= check(climbs("Koncovka", LOW_C, {{-12, 1}, {7, 3}, {16, 5}}, true), "a stopped one has one in two, from an octave lower");
		return ok & tiesHarmonics();
	}
}
