// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/strings/TarabTest.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <memory>
#include <iterator>
#include <string>
#include <juce_audio_basics/juce_audio_basics.h>
#include "core/engine/Engine.h"
#include "core/bodies/MaterialLibrary.h"
#include "core/bodies/NetworkSolver.h"
#include "core/modules/ParameterRegistry.h"
#include "core/strings/bridge/StringBridgeSolver.h"
#include "core/strings/StringSetConstants.hpp"
#include "core/strings/sympathetic/TarabSolver.h"
#include "core/strings/sympathetic/TarabTuning.h"
#include "core/tuning/Tuning.h"
#include "support/measure/AllocationTracker.h"
#include "support/reference/PianoReference.hpp"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		bool tunings()
		{
			using namespace tarab;
			// Independent pitch-class inventories in Howlett's order of swaras.
			const char *sets[]{"024679B", "013578A", "023579A", "014578B", "0358A", "02479",
				"024579B", "02579", "023578A", "013678B", "0245679B", "024579AB"};
			static_assert(std::size(sets) == RAGA_COUNT);
			for (int r = 0; r < RAGA_COUNT; ++r)
				for (int sa = 0; sa < MIDI_KEY_COUNT; ++sa)
				{
					bool seen[OCTAVE_SEMITONES]{};
					for (int i = 0; i < CAPACITY; ++i)
					{
						const int note = TarabTuning::pitch(r, sa, i, AUTOMATIC);
						if (note < 0 && i >= 11)
							continue;
						if (note < 0 || note > MIDI_NOTE_MAX || TarabTuning::pitch(r, sa, i, MUTED) != -1 ||
							TarabTuning::pitch(r, sa, i, FIRST_PIN + i) != i)
							return false;
						seen[(note - sa + MIDI_KEY_COUNT * OCTAVE_SEMITONES) % OCTAVE_SEMITONES] = true;
					}
					std::string degrees;
					for (int k = 0; k < OCTAVE_SEMITONES; ++k)
						if (seen[k])
							degrees += "0123456789AB"[k];
					if (degrees != sets[r])
						return false;
				}
			const int yaman[CAPACITY]{62, 61, 62, 64, 66, 68, 69, 71, 73, 74, 74, -1, -1};
			for (int i = 0; i < CAPACITY; ++i)
				if (TarabTuning::pitch(0, DEFAULT_SA, i, AUTOMATIC) != yaman[i])
					return false;
			return std::string(TarabTuning::swara(61, 62)) == "Ni" && std::string(TarabTuning::swara(68, 62)) == "Tivra Ma"
				&& TarabTuning::solfege(60) == "Do3" && TarabTuning::noteLabel(60) == "C3 (60)";
		}

		bool geometry()
		{
			const auto &steel = MaterialLibrary::get(MATERIAL_STEEL);
			const double d = tarab::GAUGE_MM * courses::MM;
			const double mu = steel.density * PI * d * d / 4.0;
			const auto &ref = TarabSolver::wire(Sitar, courses::SITAR_KEYS[3]);
			for (int k = 0; k < MIDI_KEY_COUNT; ++k)
			{
				const auto &w = TarabSolver::wire(Sitar, k);
				const double hz = std::sqrt(w.tension / mu) / (2.0 * w.length);
				const double B = PI * PI * PI * steel.young * std::pow(d, 4) / (64.0 * w.tension * w.length * w.length);
				if (!(std::abs(w.hz / Tuning::noteFrequency(k) - 1.0) < GOLDEN_TOLERANCE &&
					std::abs(w.hz / hz - 1.0) < GOLDEN_TOLERANCE && std::abs(w.dispersion / B - 1.0) < GOLDEN_TOLERANCE &&
					std::abs(w.port * w.port * w.length / (2.0 * w.tension) - 1.0) < GOLDEN_TOLERANCE &&
					std::abs(w.mass / (mu * w.length) - 1.0) < GOLDEN_TOLERANCE &&
					w.length <= courses::SITAR_LENGTH + GOLDEN_TOLERANCE && w.tension <= ref.tension + GOLDEN_TOLERANCE))
					return false;
			}
			return true;
		}

		Settings setup()
		{
			auto settings = ParameterRegistry::defaults();
			settings.values.at("m1_exciter") = ExciterPluck;
			settings.values.at("m1_string_set") = Sitar;
			settings.values.at("m1_tarab_enabled") = 1.0f;
			settings.values.at("m2_geom") = GEOM_OFF;
			return settings;
		}

		bool projection()
		{
			auto settings = setup();
			auto model = std::make_unique<Model>();
			const auto &map = model->noteMaps[0];
			if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model) || !map.jawari ||
				map.soundboard != &StringBridgeSolver::guitar() || map.tarab.count != 11)
				return false;
			settings.values.at("m1_tarab_level") = -tarab::PICKUP_LIMIT_DB;
			if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model) || map.tarab.level != 0.0 || map.tarab.count != 11)
				return false;
			settings.values.at("m1_tarab_level") = tarab::PICKUP_LIMIT_DB;
			settings.values.at("m1_tarab_solo") = 1.0f;
			if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model) || !map.tarab.solo ||
				std::abs(DB_PER_AMPLITUDE_DECADE * std::log10(map.tarab.level) - tarab::PICKUP_LIMIT_DB) > GOLDEN_TOLERANCE)
				return false;
			for (int i = 0; i < tarab::CAPACITY; ++i)
				settings.values.at("m1_" + TarabTuning::wireId(i)) = tarab::MUTED;
			if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model) || !map.jawari || map.soundboard || map.tarab.count || map.tarab.solo)
				return false;
			settings = setup();
			settings.values.at("m1_exciter") = ExciterStrike;
			settings.values.at("m1_shape") = 1.0f;
			if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model) || map.tarab.count != 11 ||
				!map.pianoKeys || map.soundboard == &StringBridgeSolver::guitar())
				return false;
			settings.values.at("m1_keytrack") = 0.0f;
			if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model) || map.tarab.count || map.soundboard)
				return false;
			settings = setup();
			settings.values.at("m1_tarab_enabled") = 0.0f;
			return NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model) && !map.tarab.count && !map.soundboard;
		}

		bool exchange()
		{
			auto settings = setup();
			auto model = std::make_unique<Model>();
			const auto &map = model->noteMaps[0];
			double peak = 0.0, worst = 0.0, returned = 0.0;
			for (double rate : piano::MODAL_RATES)
			{
				if (!NetworkSolver::solve(settings, rate, *model))
					return false;
				TarabStrings passive;
				ResonatorBank bank;
				SharedBridge body;
				const double dt = 1.0 / rate;
				passive.configure(map.tarab, rate);
				body.configure(map.soundboard, rate);
				bank.setup(model->modules[0], Tuning::noteFrequency(tarab::DEFAULT_SA), rate, false, &map);
				const auto energy = [&] { return passive.energy() + body.energy() + bank.transverseEnergy(dt); };
				body.tick(nullptr, false, &passive);
				if (energy() != 0.0 || body.pressure() != 0.0)
					return false;
				bank.tick(STRIKE_IMPULSE_SECONDS * rate, 0.0, dt);
				const double initial = energy();
				for (int i = 0; i < piano::PAD_SAMPLES; ++i)
				{
					body.connect(bank);
					body.tick(nullptr, false, &passive);
					bank.tick(0.0, 0.0, dt);
					const double ratio = energy() / initial;
					if (!(ratio >= 0.0 && ratio <= 1.0 + GOLDEN_TOLERANCE))
						return false;
					worst = std::max(worst, ratio);
					peak = std::max(peak, passive.energy() / initial);
				}
				// No held notes and no energy left in the plate. Only the passive
				// bank can now cause a measurable response at the output.
				body.reset();
				passive.configure(map.tarab, rate);
				for (int i = 0; i < piano::PAD_SAMPLES; ++i)
				{
					body.tick(nullptr, false, &passive);
					returned = std::max(returned, std::abs(body.pressure()));
				}
				passive.reset();
				if (passive.energy() != 0.0)
					return false;
			}
			std::printf("  peak E/E0 %.9f, peak sympathetic fraction %.9g, returned pressure %.9g Pa\n",
				worst, peak, returned);
			return peak > 0.0 && returned > 0.0;
		}

		bool sweeps()
		{
			auto settings = setup();
			auto model = std::make_unique<Model>();
			const auto &plan = model->noteMaps[0].tarab;
			if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model) || plan.handles(39) || plan.handles(35))
				return false;
			settings.values.at("m1_tarab_sweep") = 1;
			settings.values.at("m1_tarab_wire_2") = tarab::MUTED;
			settings.values.at("m1_tarab_wire_13") = tarab::FIRST_PIN + 60;
			settings.values.at("m1_tarab_gap_ms") = 23.5f;
			for (bool automatic : {true, false})
			{
				settings.values.at("m1_tarab_auto") = automatic;
				if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model) || !plan.handles(35) ||
					!plan.handles(39) || plan.handles(tarab::FIRST_KEY))
					return false;
				if (!(std::abs(plan.count * plan.sweepShare * plan.sweepShare - 1.0) < GOLDEN_TOLERANCE))
					return false;
				auto manual = plan;
				manual.play = true;
				TarabStrings stroke, reference;
				for (double rate : {44100.0, 48000.0})
				for (int direction : {1, -1})
				for (double strength : {0.25, 1.0})
				{
					const double speed = automatic ? 25.0 + strength * 175.0 : 1000.0 / 23.5;
					if (!(std::abs(plan.rates.speed(strength) / speed - 1.0) < GOLDEN_TOLERANCE))
						return false;
					stroke.configure(plan, rate);
					reference.configure(manual, rate);
					stroke.reset();
					reference.reset();
					AllocationTracker::begin();
					stroke.pluck(direction > 0 ? 39 : 35, strength);
					bool equal = true;
					int row = 0;
					for (int n = 0; n < std::lround(12 * rate / speed) + RENDER_BLOCK_SIZE; ++n)
					{
						if (row < tarab::CAPACITY && n == std::lround(row * rate / speed))
						{
							reference.pluck(tarab::FIRST_KEY + (direction > 0 ? row : 12 - row), strength * plan.sweepShare);
							++row;
						}
						double f = 0, w = 0, expected = 0;
						stroke.advance(f, w);
						reference.advance(expected, w);
						equal &= stroke.sample() == reference.sample() && f == expected;
					}
					if (AllocationTracker::end() != 0 || !equal || !(stroke.energy() > 0))
					{
						std::printf("  sweep %.0f Hz, direction %d, speed %.16g, gap %.16g, energy %.8g\n",
							rate, direction, plan.rates.speed(strength), rate / plan.rates.speed(strength), stroke.energy());
						return false;
					}
					stroke.pluck(39, strength);
					stroke.reset();
					double f = 0, w = 0;
					stroke.advance(f, w);
					if (stroke.energy() != 0)
						return false;
				}
			}
			return true;
		}

		bool directPlucks()
		{
			auto settings = setup();
			auto model = std::make_unique<Model>();
			const auto &plan = model->noteMaps[0].tarab;
			if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model) || plan.handles(tarab::FIRST_KEY))
				return false;
			settings.values.at("m1_tarab_play") = 1;
			settings.values.at("m1_tarab_wire_2") = tarab::MUTED;
			settings.values.at("m1_tarab_wire_13") = tarab::FIRST_PIN + 72;
			if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model) || !plan.play ||
				plan.handles(tarab::FIRST_KEY - 1) || plan.handles(tarab::FIRST_KEY + tarab::CAPACITY) ||
				!(std::abs(plan.nail.release * std::sqrt(plan.nail.stiffness / plan.nail.mass) - PI / 2) < GOLDEN_TOLERANCE))
				return false;
			TarabStrings wires;
			wires.configure(plan, DEFAULT_SAMPLE_RATE);
			auto engine = std::make_unique<Engine>();
			engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
			engine->updateModel(*model);
			juce::AudioBuffer<float> block(RENDER_CHANNELS, RENDER_BLOCK_SIZE);
			AllocationTracker::begin();
			bool ok = true;
			for (int i = 0; i < tarab::CAPACITY; ++i)
			{
				const int key = tarab::FIRST_KEY + i;
				const bool audible = plan.wires[i] != nullptr;
				const auto energy = [&](double velocity)
				{
					wires.reset();
					wires.pluck(key, velocity);
					for (int n = 0; n < piano::PAD_SAMPLES; ++n)
					{
						double force = 0, weight = 0;
						wires.advance(force, weight);
					}
					return wires.energy();
				};
				const double soft = energy(0.5), loud = energy(1.0);
				ok &= audible ? soft > 0 && std::abs(loud / soft - 4.0) < GOLDEN_TOLERANCE : loud == 0;
				engine->reset();
				engine->noteOn(key, 0.8f);
				engine->noteOff(key);
				double sum = 0;
				for (int n = 0; n < piano::PAD_SAMPLES; n += RENDER_BLOCK_SIZE)
				{
					engine->render(block);
					sum += block.getMagnitude(0, RENDER_BLOCK_SIZE);
				}
				ok &= std::isfinite(sum) && (sum > 0) == audible;
			}
			const auto allocations = AllocationTracker::end();
			// Its track of the sequencer plucks them as well as the keyboard: they rest when neither plays the module.
			settings.values.at("m1_keyboard") = 0;
			ok &= NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model) && plan.play;
			settings.values.at("m1_sequencer") = 0;
			return ok && allocations == 0 && NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model) && !plan.play;
		}

		bool play()
		{
			auto model = std::make_unique<Model>();
			auto engine = std::make_unique<Engine>();
			engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
			juce::AudioBuffer<float> block(RENDER_CHANNELS, RENDER_BLOCK_SIZE);
			auto settings = setup();
			settings.values.at("m1_string_bridge") = GuitarWithJawari;
			double level = 0.0, change = 0.0;
			std::size_t allocations = 0;
			std::array<float, piano::PAD_SAMPLES> reference{};
			for (bool enabled : {false, true})
			{
				settings.values.at("m1_tarab_enabled") = enabled;
				if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
					return false;
				AllocationTracker::begin();
				engine->updateModel(*model);
				engine->reset();
				engine->noteOn(tarab::DEFAULT_SA, 0.9f);
				for (int start = 0; start < piano::PAD_SAMPLES; start += RENDER_BLOCK_SIZE)
				{
					engine->render(block);
					for (int j = 0; j < RENDER_BLOCK_SIZE && j + start < piano::PAD_SAMPLES; ++j)
					{
						const double y = block.getSample(0, j);
						auto &x = reference[start + j];
						if (enabled)
						{
							level += x * x;
							change += (x - y) * (x - y);
						}
						else
							x = static_cast<float>(y);
					}
				}
				engine->noteOff(tarab::DEFAULT_SA);
				allocations += AllocationTracker::end();
			}
			std::printf("  audio thread allocations %zu, relative RMS difference %.9g\n", allocations, std::sqrt(change / level));
			return allocations == 0 && level > 0.0 && std::isfinite(change) && change > level * GOLDEN_TOLERANCE * GOLDEN_TOLERANCE;
		}
	}

	bool TarabTest::run()
	{
		const auto check = [](const char *name, bool ok)
		{
			std::printf("[%s] %s\n", ok ? "PASS" : "FAIL", name);
			return ok;
		};
		return check("All ragas and tonics, pins, mutes and names", tunings()) &&
			check("GRM wire geometry over the MIDI range", geometry()) &&
			check("Jawari, piano, empty list, keytrack and bypass", projection()) &&
			check("Energy budget and passive return at three rates", exchange()) &&
			check("Auto and manual sweeps match timed nail strikes in both directions", sweeps()) &&
			check("Direct nail release, all slots, mutes, velocity, KB and allocation-free routing", directPlucks()) &&
			check("Measured effect with the same plate and allocation-free render", play());
	}
}
