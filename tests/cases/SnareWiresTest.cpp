// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/SnareWiresTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include "models/RenderScenario.hpp"
#include "support/BandEnergy.h"
#include "support/OfflineRenderer.h"

namespace grmtest
{
	namespace
	{
		constexpr double RATTLE_HZ = 3000.0;
		constexpr double TAIL_START_SECONDS = 0.06;
		constexpr double TAIL_END_SECONDS = 0.5;
		constexpr double MIN_RATTLE_GAIN_DB = 6.0;
		constexpr double SILENCE_PEAK = 1e-5;
		constexpr int SNARE_NOTE = 60;
		constexpr float STRIKE_VELOCITY = 0.5f; // below the output stage's knee, so the drum itself is measured
		constexpr double LINEAR_PEAK = 0.7;
		constexpr float MASTER_LEVEL_DB = -24.0f;

		// A 14 in snare-side head (3 mil Mylar), struck, alone.
		RenderScenario snare(float wires, bool struck)
		{
			RenderScenario s;
			s.durationSeconds = 0.8;
			s.parameterOverrides = {{"m1_geom", 3.0f}, {"m1_material", 8.0f}, {"m1_keytrack", 0.0f}, {"m1_size", 0.356f},
									{"m1_thickness", 0.000076f}, {"m1_tension", 3000.0f}, {"m1_shape", 0.5f}, {"m1_pos", 0.35f},
									{"m1_pickup", 0.5f}, {"m1_loss", 0.004f}, {"m1_hardness", 0.85f}, {"m1_force", 6.0f},
									{"m1_out_mix", 0.3f}, {"m1_snares", wires}, {"m2_geom", 0.0f}, {"coup_level", MASTER_LEVEL_DB}};
			if (struck)
				s.events = {ScenarioEvent::noteOn(0.0, SNARE_NOTE, STRIKE_VELOCITY), ScenarioEvent::noteOff(0.7, SNARE_NOTE)};
			return s;
		}

		double peakOf(const std::vector<float> &samples, bool &finite)
		{
			double peak = 0.0;
			finite = true;
			for (float x : samples)
			{
				finite &= std::isfinite(x);
				peak = std::max(peak, static_cast<double>(std::abs(x)));
			}
			return peak;
		}
	}

	bool SnareWiresTest::run()
	{
		OfflineRenderer renderer;
		bool ok = true;
		bool finite = true;

		const double idlePeak = peakOf(renderer.render(snare(0.6f, false)), finite);
		const bool silent = finite && idlePeak < SILENCE_PEAK;
		std::printf("    [%s] wires engaged on a still head: peak %.2e (need < %.0e)\n", silent ? "ok" : "FAIL", idlePeak, SILENCE_PEAK);
		ok &= silent;

		const auto rate = DEFAULT_SAMPLE_RATE;
		const auto first = static_cast<std::size_t>(TAIL_START_SECONDS * rate), last = static_cast<std::size_t>(TAIL_END_SECONDS * rate);
		const auto bare = renderer.render(snare(0.0f, true));
		const double bareDb = BandEnergy::db(bare, rate, BandEnergy::Band::Above, RATTLE_HZ, first, last);

		for (const float tension : {0.3f, 0.9f})
		{
			const auto wired = renderer.render(snare(tension, true));
			const double peak = peakOf(wired, finite);
			const double tailDb = BandEnergy::db(wired, rate, BandEnergy::Band::Above, RATTLE_HZ, first, last);
			const bool rattles = finite && peak < LINEAR_PEAK && tailDb - bareDb >= MIN_RATTLE_GAIN_DB;
			std::printf("    [%s] strainer %.1f: above %.0f Hz in the tail %+.1f dB against no wires (need %+.0f), peak %.3f\n",
						rattles ? "ok" : "FAIL", tension, RATTLE_HZ, tailDb - bareDb, MIN_RATTLE_GAIN_DB, peak);
			ok &= rattles;
		}

		return ok;
	}
}
