// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/StringBridgeTest.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <memory>
#include <numeric>
#include <string>
#include <utility>
#include <vector>
#include "core/JawariContact.h"
#include "core/PluckSolver.h"
#include "core/exciters/PluckExciter.h"
#include "core/PluckConstants.hpp"
#include "core/NetworkSolver.h"
#include "core/ParameterRegistry.h"
#include "core/ResonatorBank.h"
#include "core/SharedBridge.h"
#include "core/StringBridgeSolver.h"
#include "core/StringSetConstants.hpp"
#include "core/Tuning.h"
#include "core/topologies/StringTopology.h"
#include "grm.hpp"
#include "support/AllocationTracker.h"
#include "support/PianoReference.hpp"
#include "support/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		bool picks()
		{
			if (PluckSolver::solve(pluck::Classic, 1, 0).release != 0.0)
				return false;
			for (int tool = pluck::Pad; tool < pluck::Count; ++tool)
			{
				const auto a = PluckSolver::solve(tool, 1, 0);
				const auto b = PluckSolver::solve(tool, 2, 4);
				for (double rate : {44100.0, 48000.0, 96000.0})
				{
					ExcitationContext c;
					c.sampleRate = rate;
					c.hardness = 1.0;
					c.pick = a;
					PluckExciter source;
					source.noteOn(c);
					double peak = 0.0, impulse = 0.0;
					for (int i = 0; i < static_cast<int>(PLUCK_PUSH_HARD_SECONDS * rate); ++i)
						peak = source.next({});
					while (source.isActive())
						impulse += source.next({});
					if (!(peak > 0.0) || std::abs(impulse / (peak * rate * a.release) - 2.0 / PI) > GOLDEN_TOLERANCE)
						return false;
				}
				std::printf("  %s %.2f us %.2f mm %.2f N/m\n", pluck::NAMES[tool], a.release * 1e6, a.width * 1e3, a.stiffness);
				if (!(a.width > 0 && a.mass > 0 && a.stiffness > 0) || std::abs(b.width - 0.02) > GOLDEN_TOLERANCE ||
					std::abs(a.release * std::sqrt(a.stiffness / a.mass) - PI / 2) > GOLDEN_TOLERANCE ||
					std::abs(b.release / a.release - (tool >= pluck::Mizrab ? 4.0 : 1.0)) > GOLDEN_TOLERANCE)
					return false;
			}
			return true;
		}

		bool referenceDesigns()
		{
			using namespace bridge;
			const auto &guitar = StringBridgeSolver::guitar();
			double mass = 0.0, zero = 0.0, radiation = 0.0;
			for (int k = 0; k < guitar.count; ++k)
			{
				const double f = guitar.frequency[k];
				const double residue = guitar.port[k] * guitar.port[k] * PLATE_MASS;
				mass += residue;
				zero += residue / (f * f / (HOLE_HZ * HOLE_HZ) - 1.0);
				radiation += guitar.port[k] * guitar.pressure[k];
				if (std::abs(PI * f / guitar.loss[k] - (k ? UPPER_Q : LOWER_Q)) > GOLDEN_TOLERANCE)
					return false;
			}
			const double expected = AIR_DENSITY * PISTON_AREA / (4.0 * PI * board::REFERENCE_DISTANCE * PLATE_MASS);
			if (guitar.count != 2 || std::abs(mass - 1.0) > GOLDEN_TOLERANCE ||
				std::abs(zero) > GOLDEN_TOLERANCE || std::abs(radiation / expected - 1.0) > GOLDEN_TOLERANCE)
				return false;

			const auto profile = StringBridgeSolver::jawari();
			for (double curve : {MIN_CURVE, 0.5f, 2.0f, MAX_CURVE})
			{
				const auto adjusted = StringBridgeSolver::jawari(curve);
				for (int i = 0; i < CONTACTS; ++i)
					if (std::abs(adjusted.distance[i] - profile.distance[i]) > GOLDEN_TOLERANCE ||
						std::abs(adjusted.gap[i] / profile.gap[i] - curve) > GOLDEN_TOLERANCE)
						return false;
			}
			const double end = courses::SITAR_LENGTH + PARABOLA_BASE / 2.0;
			const double curvature = 4.0 * HEIGHT / (PARABOLA_BASE * PARABOLA_BASE);
			const double x = profile.tangent;
			const double slope = curvature * (PARABOLA_BASE - 2.0 * x);
			const auto height = [&](double u) { return curvature * u * (PARABOLA_BASE - u); };
			if (std::abs(height(x) + slope * (end - x)) > HEIGHT * GOLDEN_TOLERANCE)
				return false;
			for (int g = 0; g < CONTACTS; ++g)
			{
				const double d = profile.distance[g];
				const double measured = height(x) + slope * d - height(x + d);
				if (!(measured > 0.0 && std::abs(measured / profile.gap[g] - 1.0) < GOLDEN_TOLERANCE))
					return false;
			}
			std::printf("  Rest tangent %.5f mm, lip %.5f mm, edge clearance %.4f um\n",
				x / courses::MM, (RIGHT_END - x) / courses::MM, profile.gap[CONTACTS - 1] / (courses::MM * courses::MM));
			return std::abs(x + profile.distance[CONTACTS - 1] - RIGHT_END) < GOLDEN_TOLERANCE;
		}

		// Independent cppgrm graph for simultaneous contacts. Use a short
		// synthetic span so that all subsets have independent normals.
		bool checkContactReduction()
		{
			constexpr int n = bridge::CONTACTS;
			JawariProfile profile;
			for (int i = 0; i < n; ++i)
			{
				profile.distance[i] = (i + 1.0) / (n + 2.0);
				profile.gap[i] = StringTopology::shape(1, profile.distance[i]);
			}
			JawariContact solver;
			JawariContact::Row normal[n]{};
			solver.configure(profile, n, 1.0, false, normal);
			for (int mask = 0; mask < (1 << n); ++mask)
			{
				double old[n]{}, q[n]{}, pickup[n]{};
				pickup[0] = 1.0;
				q[0] = -1.0;
				grm::Network network;
				for (int i = 0; i < n; ++i)
				{
					const bool closed = (mask & (1 << i)) != 0;
					network.add_node("force" + std::to_string(i), 0.0, true, !closed);
					if (closed)
						for (int j = 0; j < n; ++j)
							q[j] -= (i + 1.0) * normal[i][j];
				}
				for (int j = 0; j < n; ++j)
				{
					const auto name = "q" + std::to_string(j);
					network.add_node(name, 0.0, true);
					std::vector<std::pair<std::string, double>> row{{name, 1.0}};
					for (int i = 0; i < n; ++i)
						row.emplace_back("force" + std::to_string(i), -normal[i][j]);
					network.add_sum("motion" + name, row, q[j], GRM_EXACT_SIGMA_DEX);
				}
				for (int i = 0; i < n; ++i)
					if (mask & (1 << i))
					{
						std::vector<std::pair<std::string, double>> row;
						for (int j = 0; j < n; ++j)
							row.emplace_back("q" + std::to_string(j), normal[i][j]);
						network.add_sum("touch" + std::to_string(i), row, -normal[i][0], GRM_EXACT_SIGMA_DEX);
					}
				const auto result = network.solve();
				if (!result.converged || !(result.cost <= 1.0))
					return false;
				const double before = q[0];
				const double delta = solver.project(n, normal, old, q, pickup);
				if (std::abs(q[0] - before - delta) > GOLDEN_TOLERANCE)
					return false;
				for (int j = 0; j < n; ++j)
					if (std::abs(q[j] - result["q" + std::to_string(j)]) > GOLDEN_TOLERANCE)
						return false;
			}
			return true;
		}

		bool routes()
		{
			auto settings = ParameterRegistry::defaults();
			settings.values.at("m1_exciter") = ExciterPluck;
			auto model = std::make_unique<Model>();
			const auto &map = model->noteMaps[0];
			const auto test = [&](StringSet set, StringBridge type, bool plate, bool jawari)
			{
				settings.values.at("m1_string_set") = set;
				settings.values.at("m1_string_bridge") = type;
				return NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model) &&
					(map.soundboard == &StringBridgeSolver::guitar()) == plate && map.jawari.has_value() == jawari;
			};
			if (!test(ClassicalGuitar, FollowStringSet, true, false) || !test(Sitar, FollowStringSet, false, true) ||
				!test(WireHarp, FollowStringSet, false, false) || !test(Sitar, FixedBridge, false, false) ||
				!test(Violin, GuitarBridge, true, false) || !test(GenericStrings, JawariBridge, false, true) ||
				!test(ClassicalGuitar, GuitarWithJawari, true, true))
				return false;
			settings.values.at("m1_exciter") = ExciterStrike;
			settings.values.at("m1_shape") = 1.0f;
			if (!test(Sitar, GuitarWithJawari, false, false) || !map.pianoKeys || !map.soundboard)
				return false;
			settings.values.at("m1_keytrack") = 0.0f;
			return test(Sitar, GuitarWithJawari, false, false) && !map.pianoKeys && !map.soundboard;
		}

		bool energy(StringBridge choice)
		{
			auto settings = ParameterRegistry::defaults();
			settings.values.at("m1_exciter") = ExciterPluck;
			settings.values.at("m1_string_set") = Sitar;
			settings.values.at("m1_string_bridge") = choice;
			auto model = std::make_unique<Model>();
			double worst = 0.0, transfer = 0.0, pressure = 0.0, change = 0.0;
			size_t allocations = 0;
			for (const double rate : piano::MODAL_RATES)
			{
				if (!NetworkSolver::solve(settings, rate, *model))
					return false;
				const auto &map = model->noteMaps[0];
				auto control = map;
				control.jawari.reset();
				control.soundboard = nullptr;
				const double dt = 1.0 / rate;
				for (int key : {piano::FIRST_KEY, courses::SITAR_KEYS[3], piano::CHECK_KEY, piano::LAST_KEY})
					for (double cents : {0.0, PARAM_DETUNE_MAX_CENTS})
					{
						auto module = model->modules[0];
						module.detune = cents;
						ResonatorBank driven, resting, fixed;
						SharedBridge body;
						AllocationTracker::begin();
						body.configure(map.soundboard, rate);
						const double hz = Tuning::noteFrequency(key);
						driven.setup(module, hz, rate, false, &map);
						resting.setup(module, hz, rate, false, &map);
						fixed.setup(module, hz, rate, false, &control);
						double initial = 0.0;
						for (int i = 0; i < piano::PAD_SAMPLES; ++i)
						{
							body.connect(driven);
							body.connect(resting);
							body.tick();
							const double hit = i ? 0.0 : STRIKE_IMPULSE_SECONDS * rate;
							const double y = driven.tick(hit, 0.0, dt);
							const double baseline = fixed.tick(hit, 0.0, dt);
							resting.tick(0.0, 0.0, dt);
							const double received = resting.transverseEnergy(dt);
							const double total = body.energy() + received + driven.transverseEnergy(dt);
							if (!i)
								initial = total;
							if (!(initial > 0.0 && std::isfinite(total) && std::isfinite(y) && std::isfinite(body.pressure())))
							{
								AllocationTracker::end();
								return false;
							}
							worst = std::max(worst, total / initial);
							transfer = std::max(transfer, received / initial);
							pressure = std::max(pressure, std::abs(body.pressure()));
							change = std::max(change, std::abs(y - baseline));
						}
						allocations += AllocationTracker::end();
					}
			}
			std::printf("  %s: peak E/E0 %.9f, max transfer %.6g, peak %.6g Pa, delta %.6g, allocations %zu\n",
				bridge::NAMES[choice], worst, transfer, pressure, change, allocations);
			const bool plate = choice != JawariBridge;
			return allocations == 0 && worst <= 1.0 + GOLDEN_TOLERANCE && change > GOLDEN_TOLERANCE &&
				   (transfer > 0.0) == plate && (pressure > 0.0) == plate;
		}
	}

	bool StringBridgeTest::run()
	{
		bool ok = true;
		const auto check = [&](bool pass, const char *description)
		{
			std::printf("[%s] %s\n", pass ? "PASS" : "FAIL", description);
			ok &= pass;
		};
		check(picks(), "Plectrum release, span and contact width");
		check(referenceDesigns(), "Plate inertia, antiresonance, radiation, jawari tangent and gaps");
		check(checkContactReduction(), "All contact subsets agree with the cppgrm reference graph");
		check(routes(), "Bridge selection, overrides, keytrack bypass and piano priority");
		for (auto type : {instrument::GuitarBridge, instrument::JawariBridge, instrument::GuitarWithJawari})
			check(energy(type), instrument::bridge::NAMES[type]);
		return ok;
	}
}
