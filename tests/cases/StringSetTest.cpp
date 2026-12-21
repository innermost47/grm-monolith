// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/StringSetTest.h"
#include <cmath>
#include <array>
#include <cstdio>
#include <memory>
#include "core/NetworkSolver.h"
#include "core/NoteScaling.h"
#include "core/ParameterRegistry.h"
#include "core/ResonatorBank.h"
#include "core/StringSetConstants.hpp"
#include "core/StringSetSolver.h"
#include "core/Tuning.h"
#include "core/topologies/StringTopology.h"
#include "support/PianoReference.hpp"
#include "support/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		bool nearRatio(double a, double b)
		{
			return std::abs(a / b - 1.0) < GOLDEN_TOLERANCE;
		}

		bool checkLayout(StringSet set)
		{
			auto settings = ParameterRegistry::defaults();
			settings.values.at("m1_string_set") = set;
			settings.values.at("m1_exciter") = set == Violin ? ExciterBow : ExciterPluck;
			settings.values.at("m2_geom") = GEOM_OFF;
			auto model = std::make_unique<Model>();
			const auto &module = model->modules[0];
			const auto &map = model->noteMaps[0];
			if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model) ||
				!map.active || map.stringSet != set || map.pianoKeys)
				return false;
			const StringTopology string;
			ResonatorBank bank;
			for (int key = piano::FIRST_KEY; key <= piano::LAST_KEY; ++key)
			{
				const double hz = Tuning::noteFrequency(key);
				const int index = StringSetSolver::select(set, hz, 0);
				const auto wire = StringSetSolver::wire(set, index);
				const auto body = NoteScaling::apply(module, map, hz);
				const double length = courses::openLayout(set) || hz <= wire.hz ? wire.length : wire.length * wire.hz / hz;
				if (!nearRatio(body.size, length) || !nearRatio(string.fundamental(body), hz))
					return false;
				if (wire.tension > 0.0 && hz >= wire.hz && !nearRatio(body.tension, wire.tension))
					return false;
				if (courses::openLayout(set))
				{
					for (int j = 0; j < StringSetSolver::count(set); ++j)
						if (std::abs(std::log(hz / wire.hz)) > std::abs(std::log(hz / StringSetSolver::wire(set, j).hz)))
							return false;
				}
				else if ((index > 0 && wire.hz > hz) ||
					(index + 1 < StringSetSolver::count(set) && StringSetSolver::wire(set, index + 1).hz <= hz))
					return false;
				for (double rate : piano::MODAL_RATES)
				{
					bank.setup(module, hz, rate, false, &map);
					if (!nearRatio(bank.getMass(), body.density * PI * body.thickness * body.thickness * length / 4.0))
						return false;
					double energy = 0.0;
					for (int i = 0; i < piano::IMPULSE_FRAMES; ++i)
					{
						const double sample = bank.tick(i == 0 ? 1.0 : 0.0, 0.0, 1.0 / rate);
						energy += sample * sample;
					}
					if (!(energy > 0.0 && std::isfinite(energy)))
						return false;
				}
			}

			const auto high = StringSetSolver::wire(set, StringSetSolver::count(set) - 1);
			const auto low = StringSetSolver::wire(set, 0);
			const double target = Tuning::noteFrequency(std::round(Tuning::noteOf(high.hz)));
			auto impulse = [&]
			{
				std::array<double, RENDER_BLOCK_SIZE> samples{};
				bank.setup(module, target, DEFAULT_SAMPLE_RATE, false, &map);
				for (size_t i = 0; i < samples.size(); ++i)
					samples[i] = bank.tick(i == 0 ? 1.0 : 0.0, 0.0, 1.0 / DEFAULT_SAMPLE_RATE);
				return samples;
			};
			const auto original = impulse();
			const auto automatic = NoteScaling::apply(module, map, target);
			settings.values.at("m1_string_course") = 1.0f;
			if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
				return false;
			const auto fixed = NoteScaling::apply(module, map, target);
			const auto changed = impulse();
			double reference = 0.0, difference = 0.0;
			for (size_t i = 0; i < changed.size(); ++i)
			{
				reference += original[i] * original[i];
				difference += (original[i] - changed[i]) * (original[i] - changed[i]);
			}
			if (!(std::isfinite(difference) && difference > GOLDEN_TOLERANCE * reference))
				return false;
			if (!nearRatio(fixed.size, courses::openLayout(set) ? low.length : low.length * low.hz / target) ||
				nearRatio(fixed.thickness, automatic.thickness))
				return false;
			for (double shift : {-0.25, 0.25})
			{
				const double hz = target * std::exp2(shift / SEMITONES_PER_OCTAVE);
				const auto shifted = NoteScaling::apply(module, map, hz);
				if (!nearRatio(shifted.thickness, fixed.thickness) || !nearRatio(string.fundamental(shifted), hz))
					return false;
			}
			settings.values.at("m1_exciter") = ExciterStrike;
			settings.values.at("m1_shape") = 1.0f;
			if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model) || !map.pianoKeys || map.stringSet != GenericStrings)
				return false;
			settings.values.at("m1_keytrack") = 0.0f;
			return NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model) && !map.active && !map.pianoKeys;
		}
	}

	bool StringSetTest::run()
	{
		for (auto set : {instrument::ClassicalGuitar, instrument::Violin, instrument::WireHarp, instrument::Sitar, instrument::Tanpura})
		{
			const bool ok = checkLayout(set);
			std::printf("[%s] %s: mapping, forced wire, fractional pitch, impulse responses and piano priority\n",
				ok ? "PASS" : "FAIL", instrument::courses::NAMES[set]);
			if (!ok)
				return false;
		}
		return true;
	}
}
