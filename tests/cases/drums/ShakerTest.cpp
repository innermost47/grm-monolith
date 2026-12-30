// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/drums/ShakerTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
#include "core/drums/ShakeConstants.hpp"
#include "core/exciters/ShakeExciter.h"
#include "models/RenderScenario.hpp"
#include "support/measure/BandEnergy.h"
#include "support/render/OfflineRenderer.h"
#include "support/render/PresetSound.h"
#include "support/reference/TestConstants.hpp"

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
		const bool once = oneShakePerNote(), varied = notesDiffer();
		return rate && smooth && tempo && once && varied;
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

	// Once per note: a key held for two seconds shakes once, a tap is not cut short, and it is all over soon after.
	bool ShakerTest::oneShakePerNote()
	{
		const auto play = [](double heldSeconds)
		{
			ShakeExciter shaker;
			ExcitationContext c;
			c.sampleRate = DEFAULT_SAMPLE_RATE;
			c.hardness = 1.0;
			c.shake = shaking::cadence(shaking::ONCE, 0.0, 120.0);
			shaker.noteOn(c);
			std::vector<double> loud(20, 0.0); // tenths of a second
			for (int i = 0; i < static_cast<int>(2.0 * c.sampleRate); ++i)
			{
				if (i == static_cast<int>(heldSeconds * c.sampleRate))
					shaker.noteOff();
				loud[static_cast<std::size_t>(10.0 * i / c.sampleRate)] += std::abs(shaker.next({}));
			}
			return std::make_pair(loud, shaker.isActive());
		};
		const auto [held, stillHeld] = play(1.9);
		const auto [tap, stillTapped] = play(0.01);
		double late = 0.0;
		for (std::size_t i = 8; i < held.size(); ++i)
			late += held[i];
		const bool ok = held == tap && !stillHeld && !stillTapped && held[1] > 0.05 * held[0] && late < 1e-3 * held[0];
		std::printf("    [%s] once per note: return of the wrist %.2f of the stroke, %.1e left after 0.8 s\n", ok ? "ok" : "FAIL", held[1] / held[0], late / held[0]);
		return ok;
	}

	// Through the engine, the same key played again never gives the same shake.
	bool ShakerTest::notesDiffer()
	{
		constexpr int NOTES = 6;
		constexpr double APART = 1.0;
		// The hand only varies by a few dB; which bells the few collisions of one shake reach adds the rest.
		constexpr double WIDEST_DB = 8.0;
		RenderScenario s;
		s.durationSeconds = NOTES * APART;
		s.parameterOverrides = PresetSound::load("Sleigh Bells");
		s.parameterOverrides.push_back({std::string("m1_") + shaking::CADENCE_ID, static_cast<float>(shaking::ONCE)});
		for (int i = 0; i < NOTES; ++i)
		{
			s.events.push_back(ScenarioEvent::noteOn(i * APART, 60, 0.8f));
			s.events.push_back(ScenarioEvent::noteOff(i * APART + 0.3, 60));
		}
		const auto out = OfflineRenderer().render(s);
		std::vector<double> levels;
		for (int i = 0; i < NOTES; ++i)
			levels.push_back(BandEnergy::totalDb(out, static_cast<std::size_t>(i * APART * s.sampleRate), static_cast<std::size_t>((i + 0.5) * APART * s.sampleRate)));
		std::printf("    same key played again, dB:");
		for (double level : levels)
			std::printf(" %.1f", level);
		std::printf("\n");
		std::sort(levels.begin(), levels.end());
		double closest = 1e9;
		for (std::size_t i = 1; i < levels.size(); ++i)
			closest = std::min(closest, levels[i] - levels[i - 1]);
		const double spread = levels.back() - levels.front();
		return closest > 1e-4 && spread > 0.3 && spread < WIDEST_DB;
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
