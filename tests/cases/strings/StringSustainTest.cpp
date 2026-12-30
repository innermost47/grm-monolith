// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/strings/StringSustainTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>
#include "core/bodies/BodyConstants.hpp"
#include "core/bodies/MaterialLibrary.h"
#include "core/bodies/NetworkSolver.h"
#include "core/bodies/NoteScaling.h"
#include "core/modules/ParameterRegistry.h"
#include "core/bodies/ResonatorBank.h"
#include "core/strings/bridge/StringBridgeConstants.hpp"
#include "core/strings/bridge/StringBridgeSolver.h"
#include "core/strings/StringSetConstants.hpp"
#include "core/tuning/Tuning.h"
#include "core/strings/WireLossSolver.h"
#include "grm.hpp"
#include "support/reference/FineString.h"
#include "support/render/OfflineRenderer.h"
#include "support/render/PresetSound.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		constexpr int OPEN = courses::SITAR_KEYS[courses::SITAR_COUNT - 1];

		double decibels(double ratio) { return 10.0 * std::log10(ratio); }

		// Equation 12 of Issanchou et al. (2017) for their own string, written out apart from the solver.
		bool publishedLaw()
		{
			constexpr double D = 0.43e-3, MU = 1.17e-3, T = 180.5, E = 1.95e11, ETA = 1.8e-5, RHO = 1.2;
			const double section = PI * D * D / 4.0, inertia = PI * std::pow(D, 4.0) / 64.0;
			auto steel = MaterialLibrary::get(MATERIAL_STEEL);
			steel.density = MU / section;
			steel.young = E;
			const auto loss = WireLossSolver::solve(D, steel, T);
			double worst = 0.0;
			for (const double hz : {90.0, 300.0, 1000.0, 3000.0, 7200.0})
			{
				const double air = 2.0 * PI * ETA + 2.0 * PI * D * std::sqrt(PI * ETA * RHO * hz);
				const double q = 1.0 / (air / (2.0 * PI * MU * hz) + 4.0 * PI * PI * MU * E * inertia * 4.5e-3 * hz * hz / (T * T) + 2.03e-4);
				std::printf("  %5.0f Hz: Q %.0f, falls by 60 dB in %.1f s\n", hz, q, std::log(1e3) / loss.rate(hz));
				worst = std::max(worst, std::abs(loss.rate(hz) * q / (PI * hz) - 1.0));
			}
			return worst < 0.01;
		}

		// The makers' rule, the same tone on every parda, asks each string for a curve bent as many times more as it is shorter.
		// Sent off by a fret 8 mm under the string at two octaves, that is one curve, which steepens exponentially. Does it fit
		// on a bridge 25 to 30 mm wide? And would the plain parabola do?
		bool fitsOnABridge()
		{
			constexpr double ACTION = 0.008, LAST = 4.0, NARROW = 0.025, WIDE = 0.030; // m, the string's shortening there, m, m
			const auto open = StringBridgeSolver::jawari();
			const double length = courses::SITAR_LENGTH, bends = 2.0 * open.gap[0] / (open.distance[0] * open.distance[0]);
			const double lip = open.distance[bridge::CONTACTS - 1], top = open.tangent - bridge::PARABOLA_BASE / 2.0;
			grm::Network network;
			network.add_node("turn", 0.01);
			network.add_node("incline", 0.01);
			network.add_node("last parda", 0.02);
			network.add_node("width", 0.03);
			network.add_log("the string at two octaves", {{"turn", 1.0}}, std::log10(ACTION / (length * (1.0 - 1.0 / LAST))), GRM_EXACT_SIGMA_DEX);
			network.add_log("the same tone on every parda", {{"turn", 1.0}, {"incline", -1.0}}, std::log10(bends), GRM_EXACT_SIGMA_DEX);
			network.add_log("where it leaves", {{"last parda", 1.0}, {"incline", -1.0}}, std::log10(std::log(LAST)), GRM_EXACT_SIGMA_DEX);
			network.add_sum("curve in front of the top", {{"width", 1.0 / WIDE}, {"last parda", -1.0 / WIDE}}, (top + lip / LAST) / WIDE, GRM_EXACT_SIGMA_DEX);
			const auto solved = network.solve();
			const double flat = 12.0 * std::log2(1.0 + bends * lip / solved["turn"]);
			std::printf("  the curve takes %.1f mm of the bridge; a plain parabola would run out %.1f semitones up the neck\n", 1e3 * solved["width"], flat);

			// What the engine gives each parda is that curve, to the bend.
			bool same = true;
			for (const double shorter : {1.0, 2.0, LAST})
			{
				const auto met = open.upNeck(shorter);
				const double here = 2.0 * met.gap[0] / (met.distance[0] * met.distance[0]), slope = solved["turn"] * (shorter - 1.0);
				same &= std::abs(here / (bends + slope / solved["incline"]) - 1.0) < 1e-6 && std::abs(met.distance[3] * shorter / lip - 1.0) < 1e-9;
			}
			return solved.converged && solved.cost <= 1.0 && solved["width"] > NARROW && solved["width"] < WIDE && flat > 5.0 && flat < 14.0 && same;
		}

		std::unique_ptr<Model> sitar()
		{
			auto settings = ParameterRegistry::defaults();
			settings.values.at("m1_geom") = static_cast<float>(GEOM_STRING);
			settings.values.at("m1_exciter") = static_cast<float>(ExciterPluck);
			settings.values.at("m1_string_set") = static_cast<float>(Sitar);
			settings.values.at("m1_detune") = 0.0f;
			settings.values.at("m1_pos") = 0.17f;
			settings.values.at(std::string("m1_") + body::KIND_ID) = static_cast<float>(BodySitar);
			auto model = std::make_unique<Model>();
			return NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model) ? std::move(model) : nullptr;
		}

		// A mizrab: pulled in 2 ms, gone in a tenth of a millisecond.
		double pluck(int sample)
		{
			const double t = (sample + 0.5) / DEFAULT_SAMPLE_RATE;
			constexpr double PULL = 0.002, SLIP = 0.0001, FORCE = 6.0;
			return t < PULL ? 0.5 * FORCE * (1.0 - std::cos(PI * t / PULL)) : t < PULL + SLIP ? FORCE * std::cos(0.5 * PI * (t - PULL) / SLIP) : 0.0;
		}

		// The bank against a string followed far more finely, its end held still: what each has left after the same pluck.
		bool followsTheString(const Model &model, int key)
		{
			const auto &map = model.noteMaps[0];
			const double hz = Tuning::noteFrequency(key);
			const auto string = NoteScaling::apply(model.modules[0], map, hz);
			auto bank = std::make_unique<ResonatorBank>();
			bank->setup(model.modules[0], hz, DEFAULT_SAMPLE_RATE, false, &map);
			FineString fine(string, hz, map.jawari->upNeck(string.shorter), DEFAULT_SAMPLE_RATE);
			constexpr double START = 0.0025, MARKS[]{0.02, 0.05, 0.1, 0.15};
			double bankStart = 0.0, fineStart = 0.0, worst = 0.0;
			std::size_t mark = 0;
			std::printf("  key %d, %d modes, %d steps:", key, bank->getModeCount(), bank->getSteps());
			for (int i = 0; mark < std::size(MARKS); ++i)
			{
				const double force = pluck(i), t = (i + 1) / DEFAULT_SAMPLE_RATE;
				bank->tick(force, 0.0, 1.0 / DEFAULT_SAMPLE_RATE);
				fine.tick(force);
				const bool starts = bankStart == 0.0 && t >= START;
				if (!starts && t < START + MARKS[mark])
					continue;
				const double has = bank->transverseEnergy(1.0 / DEFAULT_SAMPLE_RATE), should = fine.energy(bank->getModeCount());
				if (starts)
				{
					bankStart = has;
					fineStart = should;
					continue;
				}
				worst = std::max(worst, std::abs(decibels(has / bankStart) - decibels(should / fineStart)));
				std::printf(" %.1f (%.1f)", decibels(has / bankStart), decibels(should / fineStart));
				++mark;
			}
			std::printf(" dB, %.1f apart\n", worst);
			return worst < 2.0;
		}

		// A bend that asks the bank for more steps changes how the string is followed, not the string.
		bool changesStepsSilently(const Model &model)
		{
			const auto &map = model.noteMaps[0];
			auto bank = std::make_unique<ResonatorBank>(), steady = std::make_unique<ResonatorBank>();
			const auto stepsAt = [&](double hz)
			{
				bank->setup(model.modules[0], hz, DEFAULT_SAMPLE_RATE, false, &map);
				return bank->getSteps();
			};
			double low = Tuning::noteFrequency(OPEN + 7), high = Tuning::noteFrequency(OPEN + 19);
			const int few = stepsAt(low);
			if (stepsAt(high) <= few)
				return false;
			while (high / low > 1.0 + 1e-9)
				(stepsAt(std::sqrt(low * high)) > few ? high : low) = std::sqrt(low * high);
			constexpr double DT = 1.0 / DEFAULT_SAMPLE_RATE;
			for (auto *b : {bank.get(), steady.get()})
				b->setup(model.modules[0], low, DEFAULT_SAMPLE_RATE, false, &map);
			const int when = static_cast<int>(0.05 * DEFAULT_SAMPLE_RATE), until = when + static_cast<int>(0.001 * DEFAULT_SAMPLE_RATE);
			double peak = 0.0, apart = 0.0;
			for (int i = 0; i < until; ++i)
			{
				if (i == when)
					bank->setup(model.modules[0], high, DEFAULT_SAMPLE_RATE, true, &map);
				const double a = bank->tick(pluck(i), 0.0, DT), b = steady->tick(pluck(i), 0.0, DT);
				if (i >= when / 2)
					peak = std::max(peak, std::abs(b));
				apart = std::max(apart, std::abs(a - b));
			}
			std::printf("  %d to %d steps at %.0f Hz: %.2f %% of the peak within a millisecond\n", few, bank->getSteps(), low, 100.0 * apart / peak);
			return bank->getSteps() > few && apart < 0.03 * peak;
		}

		// Level (dB) of a note of the factory sitar, half a second after it was plucked.
		double leftAfterHalfASecond(int key)
		{
			RenderScenario scenario;
			scenario.durationSeconds = 0.55;
			scenario.parameterOverrides = PresetSound::load("Sitar");
			scenario.events = {ScenarioEvent::noteOn(0.0, key, 0.8f)};
			const auto audio = OfflineRenderer().render(scenario);
			const std::size_t from = static_cast<std::size_t>(0.5 * DEFAULT_SAMPLE_RATE) * RENDER_CHANNELS;
			double sum = 0.0;
			for (std::size_t i = from; i < audio.size(); ++i)
				sum += static_cast<double>(audio[i]) * audio[i];
			return decibels(sum / static_cast<double>(audio.size() - from) + 1e-15);
		}

		// The high notes used to be choked by the bridge, 9 dB under the open string on average.
		bool rings()
		{
			const double open = leftAfterHalfASecond(OPEN);
			double high = 0.0;
			const std::vector<int> keys{72, 76, 79, 81, 84};
			for (int key : keys)
			{
				const double level = leftAfterHalfASecond(key);
				std::printf("  key %d: %.1f dB\n", key, level);
				high += level / static_cast<double>(keys.size());
			}
			std::printf("  high notes %.1f dB, open string %.1f dB\n", high, open);
			return high > open - 5.0;
		}
	}

	bool StringSustainTest::run()
	{
		bool ok = true;
		const auto check = [&](bool pass, const char *description)
		{
			std::printf("[%s] %s\n", pass ? "PASS" : "FAIL", description);
			ok &= pass;
		};
		check(publishedLaw(), "A wire loses what its published law says");
		check(fitsOnABridge(), "One curve gives every parda the same tone, and fits on a real bridge");
		const auto model = sitar();
		if (!model)
			return false;
		for (int up : {0, 12, 24, 29})
			check(followsTheString(*model, OPEN + up), "The bank loses what the string loses");
		check(changesStepsSilently(*model), "A bend crosses a change of steps unheard");
		check(rings(), "The high notes of the factory sitar ring");
		return ok;
	}
}
