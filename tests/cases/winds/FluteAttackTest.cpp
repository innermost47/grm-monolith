// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/winds/FluteAttackTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "core/winds/BreathKnobs.hpp"
#include "core/winds/FluteConstants.hpp"
#include "support/reference/TestConstants.hpp"
#include "support/stage/Flutist.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		using Sound = HeldNote::Sound;

		constexpr double SLICE = 0.004;
		constexpr double SETTLED = 0.5; // s
		constexpr int TIMES = 16;

		bool check(bool condition, const char *what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what);
			return condition;
		}

		Sound cut(const Sound &x, double from, double to)
		{
			const auto at = [&](double seconds) { return x.begin() + static_cast<std::ptrdiff_t>(seconds * DEFAULT_SAMPLE_RATE); };
			return Sound(at(from), at(to));
		}

		// How far the first instants are from the held note, and when it is nearly there.
		struct Start
		{
			double first = 0.0, air = -200.0, falls = 0.0, half = 0.0; // dB of the held note, dB lost on the way, s
		};

		Start startOf(const Sound &x)
		{
			const double held = HeldNote::level(cut(x, SETTLED, 1.0));
			Start start;
			double most = -200.0;
			for (double at = 0.0; at < SETTLED && start.half == 0.0; at += SLICE)
			{
				const double now = HeldNote::level(cut(x, at, at + SLICE)) - held;
				if (at == 0.0)
					start.first = now;
				if (at < 0.03)
					start.air = std::max(start.air, now);
				most = std::max(most, now);
				start.falls = std::max(start.falls, most - now);
				if (now > -6.0)
					start.half = at;
			}
			return start;
		}

		// Air first, the note after it: a pluck has all of its sound at once, and loses some before the breath takes over.
		bool airComesFirst()
		{
			bool ok = true;
			for (int id = FluteFree + 1; id < FluteCount; ++id)
				for (double velocity : {0.25, 0.6, 0.95})
				{
					Flutist who(id);
					who.play(velocity);
					const Start start = startOf(who.hear(1.0));
					std::printf("  %-22s struck %.2f: %4.0f dB at once, %4.0f dB of air, %3.1f dB lost on the way, there in %3.0f ms\n", flutes::NAMES[id], velocity, start.first, start.air, start.falls, 1e3 * start.half);
					ok &= start.first < -40.0 && start.air > -36.0 && start.falls < 5.0 && start.half < 0.15;
				}
			return check(ok, "air comes into the pipe, then the note takes it");
		}

		// From the quickest breath to the slowest, with no chiff and with the most of it.
		bool knobsDoTheirWork()
		{
			bool ok = true;
			double before = 0.0;
			for (double attack : {5.0, 45.0, 300.0})
			{
				Flutist who(FluteConcert);
				who.set("jet_attack", attack);
				who.play();
				const Start start = startOf(who.hear(1.0));
				std::printf("  attack %3.0f ms: there in %3.0f ms, %4.0f dB at once\n", attack, 1e3 * start.half, start.first);
				ok &= start.half > before && start.first < -20.0;
				before = start.half;
			}
			double airs[2];
			for (int most : {0, 1})
			{
				Flutist who(FluteConcert);
				who.set("jet_chiff", 4.0 * most);
				who.play();
				airs[most] = startOf(who.hear(1.0)).air;
			}
			std::printf("  chiff from none to the most: %.0f to %.0f dB of air\n", airs[0], airs[1]);
			return check(ok && airs[1] > airs[0] + 6.0, "Attack and Chiff shape the start");
		}

		// The same key, as hard, many times over: always the same harmonic.
		bool leapsTheSame()
		{
			bool ok = true;
			for (int id = FluteFree + 1; id < FluteCount; ++id)
				for (double leap : {25.0, 45.0})
					for (double velocity : {0.8, 1.0})
					{
						Flutist who(id);
						who.set(flutes::LEAP_ID, leap);
						for (int i = 0; i < TIMES; ++i)
						{
							who.play(velocity);
							who.hear(0.3);
							const int spoken = who.harmonic(who.hear(0.1));
							if (spoken != (flutes::SPECS[id].geom == GEOM_CLOSED_TUBE ? 3 : 2))
							{
								std::printf("  %s, leap %.0f, struck %.2f: harmonic %d\n", flutes::NAMES[id], leap, velocity, spoken);
								ok = false;
							}
						}
					}
			return check(ok, "a hard key always leaps to the same harmonic");
		}
	}

	bool FluteAttackTest::run()
	{
		bool ok = airComesFirst();
		ok &= knobsDoTheirWork();
		ok &= leapsTheSame();
		return ok;
	}
}
