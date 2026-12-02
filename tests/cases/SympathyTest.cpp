// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/SympathyTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "core/CoreConstants.hpp"
#include "core/MaterialLibrary.h"
#include "core/ParameterRegistry.h"
#include "core/ResonatorBank.h"
#include "core/SympatheticCoupling.h"
#include "core/exciters/StrikePulse.h"
#include "support/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		constexpr double DT = 1.0 / DEFAULT_SAMPLE_RATE;
		constexpr double MIN_TUNED_GAIN_DB = 10.0;

		struct Result
		{
			double energyA = 0.0;	   // whole run
			double energyB = 0.0;	   // whole run
			double earlyPeak = 0.0;	   // first 0.5 s, both bodies
			double latePeak = 0.0;	   // last 0.5 s, both bodies
			bool finite = true;
		};

		instrument::BodyModuleParams body(int geom)
		{
			instrument::BodyModuleParams p;
			p.geom = geom;
			p.material = geom == instrument::GEOM_MEMBRANE ? instrument::MATERIAL_MYLAR : instrument::MATERIAL_STEEL;
			const auto &m = instrument::MaterialLibrary::get(p.material);
			p.density = m.density;
			p.young = m.young;
			p.poisson = m.poisson;
			p.thickness = geom == instrument::GEOM_MEMBRANE ? 0.00025 : 0.001;
			p.tension = geom == instrument::GEOM_MEMBRANE ? 2000.0 : 80.0;
			return p;
		}

		// Strikes body A only, couples it to body B with the given strength, runs `seconds`.
		Result simulate(int geomA, int geomB, double freqA, double freqB, double strength, double seconds)
		{
			instrument::ResonatorBank banks[instrument::NUM_MODULES];
			banks[0].setup(body(geomA), freqA, DEFAULT_SAMPLE_RATE, false);
			banks[1].setup(body(geomB), freqB, DEFAULT_SAMPLE_RATE, false);
			for (int i = 2; i < instrument::NUM_MODULES; ++i)
				banks[i].setup(instrument::BodyModuleParams{}, 1.0, DEFAULT_SAMPLE_RATE, false);

			instrument::CouplingMatrix matrix;
			matrix.strength[0][1] = matrix.strength[1][0] = strength;
			matrix.transmission[0][1] = matrix.transmission[1][0] = 1.0;
			instrument::SympatheticCoupling coupling;
			coupling.configure(matrix, banks);

			instrument::StrikePulse pulse;
			pulse.trigger(3.0 * instrument::STRIKE_IMPULSE_SECONDS, 0.001, DT);

			Result r;
			const int total = static_cast<int>(seconds * DEFAULT_SAMPLE_RATE);
			const int window = static_cast<int>(0.5 * DEFAULT_SAMPLE_RATE);
			double forces[instrument::NUM_MODULES];
			for (int n = 0; n < total; ++n)
			{
				coupling.computeForces(banks, forces);
				const double a = banks[0].tick(pulse.next(), forces[0], DT);
				const double b = banks[1].tick(0.0, forces[1], DT);
				if (!std::isfinite(a) || !std::isfinite(b))
				{
					r.finite = false;
					return r;
				}
				r.energyA += a * a;
				r.energyB += b * b;
				const double peak = std::max(std::abs(a), std::abs(b));
				if (n < window)
					r.earlyPeak = std::max(r.earlyPeak, peak);
				if (n >= total - window)
					r.latePeak = std::max(r.latePeak, peak);
			}
			return r;
		}

		double db(double ratio) { return 10.0 * std::log10(ratio); }
	}

	bool SympathyTest::run()
	{
		using namespace instrument;
		bool ok = true;

		const double a3 = 220.0;
		const auto tuned = simulate(GEOM_STRING, GEOM_STRING, a3, a3, 1.0, 2.0);
		const auto detuned = simulate(GEOM_STRING, GEOM_STRING, a3, a3 * std::pow(2.0, 1.5 / 12.0), 1.0, 2.0);
		const auto alone = simulate(GEOM_STRING, GEOM_STRING, a3, a3, 0.0, 2.0);
		const double gain = db(tuned.energyB / detuned.energyB);
		const bool resonance = gain >= MIN_TUNED_GAIN_DB;
		std::printf("[%s] tuned string takes %.1f dB more energy than one detuned by 1.5 semitone (need %.0f)\n",
					resonance ? "PASS" : "FAIL", gain, MIN_TUNED_GAIN_DB);
		ok &= resonance;

		const double reaction = std::abs(db(tuned.energyA / alone.energyA));
		const bool bidirectional = reaction > 0.1 && alone.energyB == 0.0;
		std::printf("[%s] the struck string feels its sympathetic partner (%.2f dB change), silence without coupling\n",
					bidirectional ? "PASS" : "FAIL", reaction);
		ok &= bidirectional;

		int unstable = 0;
		for (int a = GEOM_STRING; a < GEOM_COUNT; ++a)
		{
			for (int b = GEOM_STRING; b < GEOM_COUNT; ++b)
			{
				const auto r = simulate(a, b, 110.0, 110.0, 1.0, 3.0);
				if (!r.finite || r.latePeak > r.earlyPeak)
				{
					++unstable;
					std::printf("      unstable pair %d-%d: early peak %.3g late peak %.3g\n", a, b, r.earlyPeak, r.latePeak);
				}
			}
		}
		std::printf("[%s] every pair of bodies stays stable and decays at full sympathy (%d unstable)\n", unstable == 0 ? "PASS" : "FAIL", unstable);
		ok &= unstable == 0;

		return ok;
	}
}
