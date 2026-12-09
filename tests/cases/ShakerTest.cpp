// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/ShakerTest.h"
#include <cstdio>
#include <vector>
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
		return rate && smooth;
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
