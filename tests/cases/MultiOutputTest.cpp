// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/MultiOutputTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
#include "core/CoreConstants.hpp"
#include "core/Engine.h"
#include "core/NetworkSolver.h"
#include "core/ParameterRegistry.h"
#include "models/OutputBuses.hpp"
#include "support/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		constexpr double DURATION_SECONDS = 1.0;
		constexpr double SILENT = 1e-7;
		constexpr int CHANNELS = 2 * (1 + instrument::NUM_MODULES);

		struct Render
		{
			std::vector<float> main;
			double stemPeak[instrument::NUM_MODULES] = {};
		};

		// Module 1 a string, module 2 a plate, modules 3 and 4 silent; a chord on both.
		Render render(bool withStems)
		{
			auto settings = instrument::ParameterRegistry::defaults();
			settings.values["m1_geom"] = 1.0f;
			settings.values["m2_geom"] = 5.0f;
			settings.values["m3_geom"] = 0.0f;
			settings.values["m4_geom"] = 0.0f;
			instrument::Model model;
			auto engine = std::make_unique<instrument::Engine>();
			engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
			Render result;
			if (!instrument::NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, model) || !engine->updateModel(model))
				return result;
			for (int note : {48, 55, 60, 64})
				engine->noteOn(note, 1.0f);

			std::vector<float> channels[CHANNELS];
			for (auto &c : channels)
				c.assign(RENDER_BLOCK_SIZE, 0.0f);
			instrument::OutputBuses buses;
			buses.mainLeft = channels[0].data();
			buses.mainRight = channels[1].data();
			for (int m = 0; m < instrument::NUM_MODULES && withStems; ++m)
			{
				buses.moduleLeft[m] = channels[2 + 2 * m].data();
				buses.moduleRight[m] = channels[3 + 2 * m].data();
			}

			const int blocks = static_cast<int>(DURATION_SECONDS * DEFAULT_SAMPLE_RATE / RENDER_BLOCK_SIZE);
			for (int b = 0; b < blocks; ++b)
			{
				engine->beginBlock();
				engine->renderRange(buses, 0, RENDER_BLOCK_SIZE);
				engine->endBlock();
				for (int i = 0; i < RENDER_BLOCK_SIZE; ++i)
				{
					result.main.push_back(channels[0][static_cast<size_t>(i)]);
					result.main.push_back(channels[1][static_cast<size_t>(i)]);
				}
				for (int m = 0; m < instrument::NUM_MODULES && withStems; ++m)
					for (int ch = 0; ch < 2; ++ch)
						for (float x : channels[2 + 2 * m + ch])
							result.stemPeak[m] = std::max(result.stemPeak[m], static_cast<double>(std::abs(x)));
			}
			return result;
		}
	}

	bool MultiOutputTest::run()
	{
		const auto plain = render(false);
		const auto stems = render(true);
		bool ok = true;

		const bool sameMain = !plain.main.empty() && plain.main == stems.main;
		std::printf("    [%s] main mix identical with and without stems\n", sameMain ? "ok" : "FAIL");
		ok &= sameMain;

		for (int m = 0; m < instrument::NUM_MODULES; ++m)
		{
			const bool sounding = m < 2;
			const double peak = stems.stemPeak[m];
			const bool passed = sounding ? (peak > SILENT && peak < instrument::OUTPUT_CEILING) : peak < SILENT;
			std::printf("    [%s] %s stem: peak %.4f (%s)\n", passed ? "ok" : "FAIL", instrument::MODULE_NAMES[m], peak,
						sounding ? "sounds, below the ceiling" : "silent module, silent stem");
			ok &= passed;
		}
		return ok;
	}
}
