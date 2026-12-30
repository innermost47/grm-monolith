// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/strings/StringBridgeTest.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <memory>
#include <numeric>
#include <string>
#include <utility>
#include <vector>
#include "core/bodies/BodyConstants.hpp"
#include "core/strings/JawariContact.h"
#include "core/engine/ModularVoice.h"
#include "core/strings/PluckSolver.h"
#include "core/exciters/PluckExciter.h"
#include "core/strings/PluckConstants.hpp"
#include "core/bodies/NetworkSolver.h"
#include "core/modules/ParameterRegistry.h"
#include "core/bodies/ResonatorBank.h"
#include "core/strings/bridge/SharedBridge.h"
#include "core/strings/bridge/StringBridgeSolver.h"
#include "core/strings/StringSetConstants.hpp"
#include "core/tuning/Tuning.h"
#include "core/bodies/topologies/StringTopology.h"
#include "grm.hpp"
#include "support/measure/AllocationTracker.h"
#include "support/reference/PianoReference.hpp"
#include "support/reference/TestConstants.hpp"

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
			if (profile.spring != 0.0 || profile.damping != 0.0)
				return false;
			for (int i = 1; i < static_cast<int>(std::size(THREAD_MM)); ++i)
			{
				const auto jiva = StringBridgeSolver::jawari(1.0, i);
				const double span = BRIDGE_CENTRE - THREAD_MM[i] * 0.001;
				if (std::abs(jiva.threadLift / (curvature * span * span) - 1.0) > GOLDEN_TOLERANCE ||
					jiva.distance[0] != BRIDGE_CENTRE || jiva.gap[0] != 0.0 || jiva.spring <= 0.0 || jiva.damping <= 0.0)
					return false;
			}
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
		bool checkContactReduction(bool threaded)
		{
			constexpr int n = bridge::CONTACTS;
			JawariProfile profile = threaded ? StringBridgeSolver::jawari(1.0, 2) : JawariProfile{};
			const double dt = 1.0 / DEFAULT_SAMPLE_RATE;
			const double step = dt * dt / 0.000483; // DAFx-16, Table 1, one metre of steel
			double cotton[n]{};
			for (int i = 0; i < n; ++i)
			{
				profile.distance[i] = (i + 1.0) / (n + 2.0);
				profile.gap[i] = StringTopology::shape(1, profile.distance[i]);
				const double wave = (i + 1) * PI;
				const double half = bridge::THREAD_WIDTH * 0.5;
				cotton[i] = SQRT2 * (std::cos(wave * (profile.threadPosition - half)) -
					std::cos(wave * (profile.threadPosition + half))) / (wave * bridge::THREAD_WIDTH);
			}
			JawariContact solver;
			JawariContact::Row normal[n]{};
			solver.configure(profile, n, 1.0, false, normal, step, dt);
			for (int mask = 0; mask < (1 << n); ++mask)
			{
				double old[n]{}, q[n]{}, pickup[n]{};
				pickup[0] = 1.0;
				q[0] = -1.0;
				grm::Network network;
				for (int j = 0; j < n; ++j)
					network.add_node("q" + std::to_string(j), 0.0, true);
				if (threaded)
				{
					old[0] = 0.5;
					network.add_node("reaction", 0.0, true);
					std::vector<std::pair<std::string, double>> row{{"reaction", 1.0}};
					const double elastic = profile.spring * step / 2.0;
					const double viscous = profile.damping * step / (2.0 * dt);
					const double previous = (elastic - viscous) * cotton[0] * old[0];
					for (int j = 0; j < n; ++j)
					{
						row.emplace_back("q" + std::to_string(j), (elastic + viscous) * cotton[j]);
						q[j] += (previous - (elastic + viscous) * cotton[0]) * cotton[j];
					}
					network.add_sum("cotton", row, -previous, GRM_EXACT_SIGMA_DEX);
				}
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
					std::vector<std::pair<std::string, double>> row{{name, 1.0}};
					if (threaded)
						row.emplace_back("reaction", -cotton[j]);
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
				{
					std::printf("  contact graph thread %d mask %d cost %.9g\n", threaded, mask, result.cost);
					return false;
				}
				const double before = q[0];
				const double delta = solver.project(n, normal, old, q, pickup);
				if (std::abs(q[0] - before - delta) > GOLDEN_TOLERANCE)
					return false;
				for (int j = 0; j < n; ++j)
					if (std::abs(q[j] - result["q" + std::to_string(j)]) > GOLDEN_TOLERANCE)
					{
						std::printf("  thread %d mask %d mode %d: %.12g vs %.12g\n",
							threaded, mask, j, q[j], result["q" + std::to_string(j)]);
						return false;
					}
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
			settings.values.erase("m1_jawari_thread");
			if (!test(Sitar, FollowStringSet, false, true) || map.jawari->spring != 0.0)
				return false;
			settings.values["m1_jawari_thread"] = 2.0f;
			if (!test(Sitar, FollowStringSet, false, true) || map.jawari->spring <= 0.0 ||
				!test(Sitar, FixedBridge, false, false))
				return false;
			settings.values.at("m1_exciter") = ExciterStrike;
			settings.values.at("m1_shape") = 1.0f;
			if (!test(Sitar, GuitarWithJawari, false, false) || !map.pianoKeys || !map.soundboard)
				return false;
			settings.values.at("m1_keytrack") = 0.0f;
			return test(Sitar, GuitarWithJawari, false, false) && !map.pianoKeys && !map.soundboard;
		}

		bool freeRing(StringSet set, int thread, int key)
		{
			auto settings = ParameterRegistry::defaults();
			settings.values.at("m1_exciter") = ExciterPluck;
			settings.values.at("m1_string_set") = set;
			settings.values.at("m1_jawari_thread") = static_cast<float>(thread);
			settings.values.at("m2_geom") = GEOM_OFF;
			auto model = std::make_unique<Model>();
			if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
				return false;
			auto held = std::make_unique<ModularVoice>();
			auto released = std::make_unique<ModularVoice>();
			auto muted = std::make_unique<ModularVoice>();
			held->start(*model, key, 0.7, DEFAULT_SAMPLE_RATE);
			released->start(*model, key, 0.7, DEFAULT_SAMPLE_RATE);
			model->modules[0].release = 1.0;
			muted->start(*model, key, 0.7, DEFAULT_SAMPLE_RATE);
			model->modules[0].release = DEFAULT_DAMPER;
			constexpr int second = static_cast<int>(DEFAULT_SAMPLE_RATE);
			double attack = 0.0, tail = 0.0, stopped = 0.0;
			bool same = true;
			AllocationTracker::begin();
			for (int i = 0; i < 3 * second; ++i)
			{
				if (i == second / 8)
				{
					released->release();
					muted->release();
				}
				const double a = held->tick(*model).left;
				const double b = released->tick(*model).left;
				const double c = muted->tick(*model).left;
				same &= a == b;
				if (i < second / 2)
					attack += b * b;
				if (i >= 5 * second / 2)
				{
					tail += b * b;
					stopped += c * c;
				}
			}
			const auto allocations = AllocationTracker::end();
			const int modes = held->body(0).getModeCount();
			std::printf("  %s MIDI %d: %d modes, 2.5-3 s relative to attack %.2f dB, held == released %d\n",
				courses::NAMES[set], key, modes, 10.0 * std::log10(tail / attack), same);
			// A 40 dB regression floor over this window, independent of output gain.
			return same && allocations == 0 && modes > MODES_PER_MODULE && attack > 0.0 &&
				tail > attack * 1.0e-4 && stopped < tail * GOLDEN_TOLERANCE && !held->takeDivergence();
		}

		bool energy(StringBridge choice, int thread = 0, int kind = BodyNone)
		{
			auto settings = ParameterRegistry::defaults();
			settings.values.at("m1_exciter") = ExciterPluck;
			settings.values.at("m1_string_set") = Sitar;
			settings.values.at("m1_string_bridge") = choice;
			settings.values.at("m1_jawari_thread") = static_cast<float>(thread);
			settings.values.at(std::string("m1_") + body::KIND_ID) = static_cast<float>(kind);
			auto model = std::make_unique<Model>();
			double worst = 0.0, transfer = 0.0, pressure = 0.0, change = 0.0;
			size_t allocations = 0;
			for (const double rate : piano::MODAL_RATES)
			{
				if (!NetworkSolver::solve(settings, rate, *model))
					return false;
				const auto &map = model->noteMaps[0];
				if (thread && (!map.jawari || map.jawari->threadPosition <= 0.0))
					return false;
				auto control = map;
				control.jawari.reset();
				control.soundboard = nullptr;
				control.body = {};
				const double dt = 1.0 / rate;
				for (int key : {piano::FIRST_KEY, courses::SITAR_KEYS[3], piano::CHECK_KEY, piano::LAST_KEY})
					for (double cents : {0.0, PARAM_DETUNE_MAX_CENTS})
					{
						auto module = model->modules[0];
						module.detune = cents;
						ResonatorBank driven, resting, fixed;
						SharedBridge body;
						AllocationTracker::begin();
						body.configure(map.board(), rate);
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
			std::printf("  %s, %s: peak E/E0 %.9f, max transfer %.6g, peak %.6g Pa, delta %.6g, allocations %zu\n",
				bridge::NAMES[choice], body::SHAPES[kind].name, worst, transfer, pressure, change, allocations);
			const bool plate = choice != JawariBridge || kind != BodyNone;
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
		check(checkContactReduction(false) && checkContactReduction(true), "All contact subsets with and without cotton agree with cppgrm");
		check(routes(), "Bridge selection, overrides, keytrack bypass and piano priority");
		for (auto type : {instrument::GuitarBridge, instrument::JawariBridge, instrument::GuitarWithJawari})
			check(energy(type), instrument::bridge::NAMES[type]);
		for (int thread = 1; thread < static_cast<int>(std::size(instrument::bridge::THREAD_MM)); ++thread)
			check(energy(instrument::JawariBridge, thread), "Jiva passive contact");
		check(energy(instrument::GuitarWithJawari, 2), "Jiva with guitar plate");
		for (int kind = instrument::BodyNone + 1; kind < instrument::BodyKindCount; ++kind)
		{
			check(energy(instrument::JawariBridge, 0, kind), instrument::body::SHAPES[kind].name);
			check(energy(instrument::JawariBridge, 2, kind), "Same body, jiva under the string");
			check(energy(instrument::FixedBridge, 0, kind), "Same body, bare bridge");
		}
		for (int key : {36, 43, 48})
			check(freeRing(instrument::Tanpura, 0, key), "Open drone survives note-off and responds to deliberate damping");
		check(freeRing(instrument::Sitar, instrument::bridge::TANPURA_THREAD, 55), "Threaded sitar treble sustain");
		return ok;
	}
}
