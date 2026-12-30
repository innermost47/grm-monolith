// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/bodies/SolverRobustnessTest.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <memory>
#include <thread>
#include <vector>
#include <juce_audio_basics/juce_audio_basics.h>
#include "core/engine/Engine.h"
#include "core/bodies/NetworkSolver.h"
#include "core/modules/ParameterRegistry.h"
#include "support/reference/TestConstants.hpp"
#include "support/reference/TestPart.h"

namespace grmtest
{
	namespace
	{
		constexpr int RENDER_BLOCKS = 8;
		constexpr double SENTINEL_LEVEL = 12345.0;

		bool rendersFinite(const instrument::Model &model)
		{
			auto engine = std::make_unique<instrument::Engine>();
			engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
			if (!engine->updateModel(model))
				return false;

			engine->noteOn(60, 1.0f);
			for (int m = 0; m < instrument::NUM_MODULES; ++m)
				engine->triggerSequencerModule(m, 60, 1.0f);

			juce::AudioBuffer<float> buffer(RENDER_CHANNELS, RENDER_BLOCK_SIZE);
			for (int b = 0; b < RENDER_BLOCKS; ++b)
			{
				buffer.clear();
				engine->render(buffer);
				for (int ch = 0; ch < RENDER_CHANNELS; ++ch)
				{
					const float *data = buffer.getReadPointer(ch);
					for (int i = 0; i < RENDER_BLOCK_SIZE; ++i)
					{
						if (!std::isfinite(data[i]))
							return false;
					}
				}
			}
			return true;
		}
	}

	bool SolverRobustnessTest::run()
	{
		const float nan = std::numeric_limits<float>::quiet_NaN();
		const float inf = std::numeric_limits<float>::infinity();

		std::atomic<int> accepted{0}, rejected{0}, failures{0};

		// Every probe stands alone: the parameters are shared out between the cores, and between the programs when there are several.
		const TestPart part = TestPart::current();
		const auto &definitions = instrument::ParameterRegistry::definitions();
		std::atomic<std::size_t> next{0};
		const auto probe = [&](const instrument::ParamDef &def)
		{
			const std::vector<float> probes = {def.min, def.max, 0.0f, -1.0f, 1.0e30f, nan, inf, -inf};
			for (float value : probes)
			{
				auto settings = instrument::ParameterRegistry::defaults();
				// Turn every module on so the probe always reaches the relational network.
				for (int m = 1; m <= instrument::NUM_MODULES; ++m)
					settings.values["m" + std::to_string(m) + "_geom"] = static_cast<float>(m);
				settings.values[def.id] = value;

				instrument::Model model;
				model.masterLevel = SENTINEL_LEVEL;

				if (instrument::NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, model))
				{
					++accepted;
					if (!rendersFinite(model))
					{
						++failures;
						std::printf("[FAIL] %s = %g accepted but renders non-finite audio\n", def.id.c_str(), value);
					}
				}
				else
				{
					++rejected;
					if (model.masterLevel != SENTINEL_LEVEL)
					{
						++failures;
						std::printf("[FAIL] %s = %g rejected but the output model was modified\n", def.id.c_str(), value);
					}
				}
			}
		};
		std::vector<std::thread> workers(std::clamp(std::thread::hardware_concurrency() / (2 * static_cast<unsigned>(part.of)), 1u, 8u));
		for (auto &worker : workers)
			worker = std::thread([&]
			{
				for (std::size_t i = next++; i < definitions.size(); i = next++)
					if (part.holds(static_cast<int>(i)))
						probe(definitions[i]);
			});
		for (auto &worker : workers)
			worker.join();

		std::printf("%d probes accepted, %d rejected, %d failures\n", accepted.load(), rejected.load(), failures.load());
		return failures == 0;
	}
}
