// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/strings/StringSetTest.h"
#include <cmath>
#include <cstdlib>
#include "core/engine/Engine.h"
#include "support/render/ListeningCopy.h"
#include <array>
#include <cstdio>
#include <memory>
#include "core/bodies/NetworkSolver.h"
#include "core/bodies/NoteScaling.h"
#include "core/modules/ParameterRegistry.h"
#include "core/bodies/ResonatorBank.h"
#include "core/strings/StringSetConstants.hpp"
#include "core/strings/StringSetSolver.h"
#include "core/tuning/Tuning.h"
#include "core/bodies/topologies/StringTopology.h"
#include "support/reference/PianoReference.hpp"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		bool nearRatio(double a, double b)
		{
			return std::abs(a / b - 1.0) < GOLDEN_TOLERANCE;
		}

		// The lane of a tanpura that plays by itself: allowed or not while the transport runs, and started at rest.
		bool checkDroneSwitches(const Model &model)
		{
			const auto loudness = [&model](bool playing, unsigned rolling, unsigned resting)
			{
				auto engine = std::make_unique<Engine>();
				engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
				engine->updateModel(model);
				engine->setDrones(rolling, resting);
				juce::AudioBuffer<float> block(2, RENDER_BLOCK_SIZE);
				float peak = 0.0f;
				const auto run = [&](double seconds)
				{
					peak = 0.0f;
					for (int start = 0; start < seconds * DEFAULT_SAMPLE_RATE; start += RENDER_BLOCK_SIZE)
					{
						block.clear();
						engine->beginBlock({playing, start / DEFAULT_SAMPLE_RATE, 60});
						engine->renderRange(block, 0, RENDER_BLOCK_SIZE);
						engine->endBlock();
						peak = std::max(peak, block.getMagnitude(0, RENDER_BLOCK_SIZE));
					}
				};
				run(0.5);
				const float sounded = peak;
				engine->setDrones(0, 0);
				run(3.0); // released, its strings ring on
				run(1.0); // longer than the time between two strokes: one more would be heard
				return std::pair(sounded, peak);
			};
			const auto [rolling, left] = loudness(true, 1, 0);
			const auto [resting, leftAtRest] = loudness(false, 0, 1);
			std::printf("    auto tanpura: %.4f rolling, %.4f once stopped; %.4f at rest, %.4f once stopped\n", rolling, left, resting, leftAtRest);
			return rolling > 0.0f && resting > 0.0f && left < 0.5f * rolling && leftAtRest < 0.5f * resting &&
				   loudness(true, 0, 1).first == 0.0f && loudness(false, 1, 0).first == 0.0f;
		}

		bool checkDrone()
		{
			auto settings = ParameterRegistry::defaults();
			settings.values.at("m1_string_set") = Tanpura;
			settings.values.at("m1_exciter") = ExciterPluck;
			settings.values.at("m1_keyboard") = settings.values.at("m1_sequencer") = 0;
			settings.values.at("m1_tanpura_auto") = 1;
			settings.values.at("m2_geom") = GEOM_OFF;
			auto model = std::make_unique<Model>();
			if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model) || !model->modules[0].autoTanpura)
				return false;
			const int expected[]{36960, 31680, 29280, 46080};
			if (!std::equal(std::begin(expected), std::end(expected), model->tanpuraSamples[0]))
				return false;
			auto engine = std::make_unique<Engine>();
			engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
			engine->updateModel(*model);
			juce::AudioBuffer<float> block(2, RENDER_BLOCK_SIZE);
			block.clear();
			engine->render(block);
			if (block.getMagnitude(0, block.getNumSamples()) != 0.f)
				return false;
			const auto path = std::getenv("GRM_TANPURA_WAV");
			std::vector<float> audio;
			const int stop = static_cast<int>((path ? 9 : 3) * DEFAULT_SAMPLE_RATE);
			for (int start = 0; start < stop + DEFAULT_SAMPLE_RATE; start += RENDER_BLOCK_SIZE)
			{
				block.clear();
				engine->beginBlock({start < stop, start / DEFAULT_SAMPLE_RATE, 60});
				engine->renderRange(block, 0, RENDER_BLOCK_SIZE);
				engine->endBlock();
				for (int i = 0; i < RENDER_BLOCK_SIZE; ++i)
					for (int c = 0; c < 2; ++c)
						audio.push_back(block.getSample(c, i));
			}
			int offset = 0;
			for (const int samples : expected)
			{
				float peak = 0;
				for (int i = 0; i < samples * 2; ++i)
				{
					const float v = audio[offset++];
					if (!std::isfinite(v))
						return false;
					peak = std::max(peak, std::abs(v));
				}
				if (peak <= 0.f)
					return false;
			}
			return checkDroneSwitches(*model) && (!path || ListeningCopy::write(audio, ListeningCopy::file(path)));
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
				if (wire.tension > 0.0 && hz >= wire.hz && !courses::pressedLayout(set) && !nearRatio(body.tension, wire.tension))
					return false;
				if (courses::openLayout(set) && !courses::pressedLayout(set))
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

	// A scale that lowers a note a little lowers its open string: the note does not go to the string below, and the next one does.
	bool checkOpenStrings()
	{
		for (const auto set : {instrument::ClassicalGuitar, instrument::Violin, instrument::Sitar, instrument::Sarod})
			for (int i = 1; i < instrument::StringSetSolver::count(set); ++i)
			{
				const double open = instrument::Tuning::noteOf(instrument::StringSetSolver::wire(set, i).hz);
				for (const auto &[below, string] : {std::pair(0.0, i), std::pair(0.3, i), std::pair(1.0, i - 1)})
					if (instrument::StringSetSolver::select(set, instrument::Tuning::noteFrequency(open - below), 0) != string)
						return false;
			}
		return true;
	}

	bool StringSetTest::run()
	{
		const bool open = checkOpenStrings();
		std::printf("[%s] An open string keeps its note in a scale that lowers it\n", open ? "PASS" : "FAIL");
		if (!open)
			return false;
		const bool drone = checkDrone();
		std::printf("[%s] Independent auto tanpura, solved stroke spacing and transport\n", drone ? "PASS" : "FAIL");
		if (!drone)
			return false;
		for (auto set : {instrument::ClassicalGuitar, instrument::Violin, instrument::WireHarp, instrument::Sitar, instrument::Tanpura, instrument::Guzheng, instrument::Sarod})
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
