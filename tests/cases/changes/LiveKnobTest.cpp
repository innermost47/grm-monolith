// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/changes/LiveKnobTest.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <memory>
#include <vector>
#include <juce_audio_basics/juce_audio_basics.h>
#include "core/engine/Engine.h"
#include "core/bodies/NetworkSolver.h"
#include "core/modules/ParameterRegistry.h"
#include "models/modules/Settings.hpp"
#include "support/render/PresetSound.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		using Clock = std::chrono::steady_clock;

		constexpr double SETTLING_SECONDS = 1.0;
		constexpr int BLOCKS = 200;
		// Of the time a block lasts. A knob moves by hand: every block may bring a new model.
		constexpr double WORST_MEDIAN = 0.5;

		double median(std::vector<double> x)
		{
			std::nth_element(x.begin(), x.begin() + x.size() / 2, x.end());
			return x[x.size() / 2];
		}

		// The load of a held note, still and while a knob turns, over the time the blocks last.
		bool turn(const char *preset, int note, const char *knob, float from, float to, unsigned outputs = 0)
		{
			auto settings = ParameterRegistry::defaults();
			for (const auto &[id, value] : PresetSound::load(preset))
				settings.values[id] = value;
			std::unique_ptr<Model> models[2] = {std::make_unique<Model>(), std::make_unique<Model>()};
			for (int i = 0; i < 2; ++i)
			{
				settings.values[knob] = i ? to : from;
				NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *models[i]);
			}
			auto engine = std::make_unique<Engine>();
			engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE, outputs);
			engine->updateModel(*models[0]);
			juce::AudioBuffer<float> buffer(RENDER_CHANNELS, RENDER_BLOCK_SIZE);
			juce::ScopedNoDenormals noDenormals;
			const double lasts = RENDER_BLOCK_SIZE / DEFAULT_SAMPLE_RATE;
			const auto share = [lasts](Clock::time_point since) { return std::chrono::duration<double>(Clock::now() - since).count() / lasts; };
			std::vector<double> silent, still, taking, turning;
			for (int i = 0; i < BLOCKS; ++i)
			{
				const auto start = Clock::now();
				engine->render(buffer);
				silent.push_back(share(start));
			}
			engine->noteOn(note, 0.8f);
			for (int i = 0; i < SETTLING_SECONDS / lasts; ++i)
				engine->render(buffer);
			for (int i = 0; i < BLOCKS; ++i)
			{
				const auto start = Clock::now();
				engine->render(buffer);
				still.push_back(share(start));
			}
			for (int i = 0; i < BLOCKS; ++i)
			{
				const auto start = Clock::now();
				engine->updateModel(*models[(i + 1) % 2]);
				taking.push_back(share(start));
				engine->render(buffer);
				turning.push_back(share(start));
			}
			const double moved = median(turning);
			std::printf("  %s outputs, %-16s %-14s silent %3.0f %%, still %3.0f %%, while the knob turns %3.0f %% (%.0f %% to take the model, worst block %.0f %%)%s\n", outputs ? "separate" : "main    ", preset, knob, 100.0 * median(silent), 100.0 * median(still),
				100.0 * moved, 100.0 * median(taking), 100.0 * *std::max_element(turning.begin(), turning.end()), moved < WORST_MEDIAN ? "" : "  TOO SLOW");
			return moved < WORST_MEDIAN;
		}
	}

	bool LiveKnobTest::run()
	{
		std::printf("--- %s ---\n", name());
		constexpr unsigned SEPARATE = (1u << NUM_MODULES) - 1; // a host that opens every output
		bool pass = turn("Didgeridoo", 36, "m1_force", 5.0f, 5.1f, SEPARATE);
		pass &= turn("Djembe", 48, "m1_force", 5.0f, 5.1f, SEPARATE);
		pass &= turn("Didgeridoo", 36, "m1_lfo_rate", 1.0f, 1.1f);
		pass &= turn("Didgeridoo", 36, "m1_force", 5.0f, 5.1f);
		pass &= turn("Didgeridoo", 36, "m1_mouth_tongue", 0.4f, 0.41f);
		pass &= turn("Man Singer", 48, "m1_force", 5.0f, 5.1f);
		pass &= turn("Djembe", 48, "m1_force", 5.0f, 5.1f);
		std::printf("--- %s: %s\n", name(), pass ? "PASSED" : "FAILED");
		return pass;
	}
}
