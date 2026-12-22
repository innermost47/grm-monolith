// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/ShakerTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
#include "core/ShakeConstants.hpp"
#include "core/exciters/ShakeExciter.h"
#include "support/BandEnergy.h"
#include "support/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		constexpr double HISS_HZ = 8000.0;
		constexpr double MAX_HISS_SHARE_DB = -20.0;
		constexpr double HELD_SECONDS = 1.0;

		// One shake, its grains counted at the start (energy 1 to 0.5) and in its fading tail (energy 0.14 to
		// 0.04). Cook's grains hit at a constant rate until they stop; the old shaker made them 7 times rarer.
		constexpr int SHAKES = 16;
		constexpr double SHAKE_SECONDS = 0.2;
		constexpr double START_FROM = 0.0, START_TO = 0.03;
		constexpr double TAIL_FROM = 0.09, TAIL_TO = 0.15;
		constexpr double MIN_TAIL_RATE_SHARE = 0.75;
		constexpr double MIN_CONTACT_FORCE = 1e-15;

		bool isHit(double before, double at, double after)
		{
			return at > MIN_CONTACT_FORCE && at > before && at >= after;
		}
	}

	bool ShakerTest::run()
	{
		const bool rate = hitsKeepTheirRate();
		const bool smooth = contactsAreSmooth();
		const bool tempo = shakesFollowTheTempo();
		return rate && smooth && tempo;
	}

	// Eighth-note triplets at 90 BPM, played 0.4 of a shake late: the next shakes land on the beat while the
	// transport runs, and keep their pace from the note when it is stopped.
	bool ShakerTest::shakesFollowTheTempo()
	{
		constexpr int TRIPLET = 4, SHAKES_HEARD = 12, CONTROL = 32;
		constexpr double BPM = 90.0, LATE = 0.4, NEAR = 0.2;
		bool ok = true;
		for (const bool playing : {true, false})
		{
			ShakeExciter shaker;
			ExcitationContext c;
			c.sampleRate = DEFAULT_SAMPLE_RATE;
			c.hardness = 1.0;
			const double period = 60.0 / BPM * shaking::QUARTERS[TRIPLET];
			const auto cadence = [&](int sample)
			{
				const double beats = LATE + (playing ? sample / (period * c.sampleRate) : 0.0);
				return shaking::cadence(TRIPLET, beats * shaking::QUARTERS[TRIPLET], BPM);
			};
			c.shake = cadence(0);
			shaker.noteOn(c);
			std::vector<double> loud(static_cast<std::size_t>(SHAKES_HEARD / NEAR), 0.0); // over a fifth of a shake each
			for (int i = 0; i < static_cast<int>(SHAKES_HEARD * period * c.sampleRate); ++i)
			{
				if (i % CONTROL == 0)
				{
					c.shake = cadence(i);
					shaker.update(c);
				}
				const auto part = static_cast<std::size_t>(i / (NEAR * period * c.sampleRate));
				loud[std::min(part, loud.size() - 1)] += std::abs(shaker.next({}));
			}
			// The fifth of a shake that follows a stroke is the loudest: just after the beat, or the note.
			const int expected = playing ? static_cast<int>(std::lround((1.0 - LATE) / NEAR)) : 0;
			const int parts = static_cast<int>(std::lround(1.0 / NEAR));
			int right = 0;
			for (int s = 1; s < SHAKES_HEARD; ++s)
				right += static_cast<int>(std::max_element(loud.begin() + s * parts, loud.begin() + (s + 1) * parts) - loud.begin()) - s * parts == expected;
			const bool good = right == SHAKES_HEARD - 1;
			std::printf("    [%s] %s: %d of %d shakes in time\n", good ? "ok" : "FAIL", playing ? "transport running" : "transport stopped", right, SHAKES_HEARD - 1);
			ok &= good;
		}
		return ok;
	}

	bool ShakerTest::hitsKeepTheirRate()
	{
		ShakeExciter shaker;
		ExcitationContext c;
		c.sampleRate = DEFAULT_SAMPLE_RATE;
		const int length = static_cast<int>(SHAKE_SECONDS * c.sampleRate);
		const auto sampleAt = [&](double seconds) { return static_cast<int>(seconds * c.sampleRate); };
		int startHits = 0, tailHits = 0;

		for (int shake = 0; shake < SHAKES; ++shake)
		{
			shaker.stop();
			shaker.noteOn(c);
			shaker.noteOff(); // one shake, no reshaking
			double before = 0.0, at = shaker.next({});
			for (int i = 1; i < length; ++i)
			{
				const double after = shaker.next({});
				if (isHit(before, at, after))
				{
					startHits += (i - 1 >= sampleAt(START_FROM) && i - 1 < sampleAt(START_TO)) ? 1 : 0;
					tailHits += (i - 1 >= sampleAt(TAIL_FROM) && i - 1 < sampleAt(TAIL_TO)) ? 1 : 0;
				}
				before = at;
				at = after;
			}
		}

		const double startRate = startHits / (SHAKES * (START_TO - START_FROM));
		const double tailRate = tailHits / (SHAKES * (TAIL_TO - TAIL_FROM));
		const double share = startRate > 0.0 ? tailRate / startRate : 0.0;
		const bool ok = share >= MIN_TAIL_RATE_SHARE;
		std::printf("    [%s] hits in the fading tail: %.0f/s against %.0f/s at the start (%.2f, need >= %.2f)\n",
					ok ? "ok" : "FAIL", tailRate, startRate, share, MIN_TAIL_RATE_SHARE);
		return ok;
	}

	bool ShakerTest::contactsAreSmooth()
	{
		// A second of held shaking, the exciter's force alone: a grain's contact rises and falls smoothly
		// (t e^(-t/tau) / tau^2, tau = 0.1 ms, about -25 dB above 8 kHz), where a step would be white noise
		// (about -2 dB). The body and the room are left out: their own high modes are not hiss.
		ShakeExciter shaker;
		ExcitationContext c;
		c.sampleRate = DEFAULT_SAMPLE_RATE;
		shaker.noteOn(c);
		const int length = static_cast<int>(HELD_SECONDS * c.sampleRate);
		std::vector<float> stereo;
		stereo.reserve(static_cast<size_t>(2 * length));
		for (int i = 0; i < length; ++i)
		{
			const auto force = static_cast<float>(shaker.next({}));
			stereo.push_back(force);
			stereo.push_back(force);
		}

		const double hiss = BandEnergy::db(stereo, c.sampleRate, BandEnergy::Band::Above, HISS_HZ) - BandEnergy::totalDb(stereo);
		const bool ok = hiss < MAX_HISS_SHARE_DB;
		std::printf("    [%s] contact force above %.0f Hz: %+.1f dB of the whole (need < %+.0f)\n", ok ? "ok" : "FAIL", HISS_HZ, hiss, MAX_HISS_SHARE_DB);
		return ok;
	}
}
