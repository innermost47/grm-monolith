// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/drums/JingleTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
#include "core/drums/JingleConstants.hpp"
#include "core/bodies/MaterialLibrary.h"
#include "core/bodies/ResonatorBank.h"
#include "core/bodies/topologies/TopologyRegistry.h"
#include "support/measure/BandEnergy.h"
#include "support/render/OfflineRenderer.h"
#include "support/reference/RoomFinishOverrides.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		constexpr double RATE = 48000.0;

		bool check(bool condition, const char *what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what);
			return condition;
		}

		BodyModuleParams built(int id)
		{
			const auto &set = jingles::SETS[id];
			const auto &material = MaterialLibrary::get(set.material);
			BodyModuleParams p;
			p.geom = GEOM_BELL;
			p.exciter = ExciterShake;
			p.keytrack = false;
			p.jingles = id;
			p.material = set.material;
			p.density = material.density;
			p.young = material.young;
			p.poisson = material.poisson;
			p.size = set.diameter;
			p.thickness = set.thickness;
			p.loss = set.loss;
			return p;
		}

		std::vector<float> shaken(int id, double grains)
		{
			const auto &set = jingles::SETS[id];
			RenderScenario s;
			s.name = "jingles";
			s.sampleRate = RATE;
			s.durationSeconds = 1.0;
			s.parameterOverrides = {{"m1_geom", static_cast<float>(GEOM_BELL)}, {"m1_exciter", static_cast<float>(ExciterShake)}, {"m2_geom", 0.0f},
				{"m1_keytrack", 0.0f}, {"m1_jingles", static_cast<float>(id)}, {"m1_material", static_cast<float>(set.material)},
				{"m1_size", static_cast<float>(set.diameter)}, {"m1_thickness", static_cast<float>(set.thickness)}, {"m1_loss", static_cast<float>(set.loss)},
				{"m1_force", static_cast<float>(set.force)}, {"m1_hardness", static_cast<float>(grains)}, {"m1_release", 0.0f}, {"m1_out_mix", 1.0f}};
			RoomFinishOverrides::appendDeadest(s.parameterOverrides);
			s.events = {ScenarioEvent::noteOn(0.02, 60, 1.0f), ScenarioEvent::noteOff(0.6, 60)};
			return OfflineRenderer().render(s);
		}
	}

	bool JingleTest::run()
	{
		bool ok = true;
		// The first partial of the sets that have a published frequency (STK, Shakers.cpp), or a computed one (JingleConstants).
		const struct { int id; double hz; } published[] = {{JingleSleighBells, 2500.0}, {JingleTambourine, 5600.0}, {JingleRings, 7930.0}};
		for (const auto &p : published)
		{
			const auto params = built(p.id);
			const double hz = TopologyRegistry::forGeometry(GEOM_BELL)->fundamental(params);
			std::printf("  %s: first partial %.0f Hz, published %.0f Hz\n", jingles::SETS[p.id].name, hz, p.hz);
			ok &= check(std::abs(hz / p.hz - 1.0) < 0.03, "the bell's own size gives the published frequency");
		}

		// One collision rings one bell only; the next may ring another.
		const auto params = built(JingleSleighBells);
		const auto ring = [&](int bell)
		{
			ResonatorBank bank;
			bank.setup(params, 0.0, RATE, false);
			bank.strikeBell(bell);
			std::vector<double> out;
			for (int i = 0; i < 4800; ++i)
				out.push_back(bank.tick(i < 4 ? 1.0 : 0.0, 0.0, 1.0 / RATE));
			return out;
		};
		const auto first = ring(0), again = ring(0), other = ring(1), all = ring(-1);
		double same = 0.0, apart = 0.0, whole = 0.0, one = 0.0;
		for (std::size_t i = 0; i < first.size(); ++i)
		{
			same += std::abs(first[i] - again[i]);
			apart += (first[i] - other[i]) * (first[i] - other[i]);
			one += first[i] * first[i];
			whole += all[i] * all[i];
		}
		ok &= check(same == 0.0 && apart > 0.5 * one, "two bells of a set do not sound alike");
		ok &= check(whole > 3.0 * one, "a strike on the whole set rings every bell");

		for (int id = JingleSleighBells; id < JingleCount; ++id)
		{
			const auto out = shaken(id, jingles::SETS[id].grains);
			float top = 0.0f;
			for (float x : out)
				top = std::max(top, std::abs(x));
			const double bright = BandEnergy::db(out, RATE, BandEnergy::Band::Above, 1500.0) - BandEnergy::totalDb(out);
			std::printf("  %-20s peak %6.1f dB, above 1.5 kHz %5.1f dB of the total\n", jingles::SETS[id].name, 20.0 * std::log10(top), bright);
			ok &= check(top > 0.01f && top < 0.7f, "the set sounds, below the compressor");
			ok &= check(bright > -1.0, "and only up high");
		}
		return ok;
	}
}
