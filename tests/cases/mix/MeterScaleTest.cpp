// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/mix/MeterScaleTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
#include "core/engine/CoreConstants.hpp"
#include "core/engine/Engine.h"
#include "core/bodies/NetworkSolver.h"
#include "core/modules/ParameterRegistry.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		constexpr double DURATION_SECONDS = 1.0;
		constexpr int CHORD[] = {48, 55, 60, 64};
		constexpr float DEFAULT_VELOCITY = 0.8f;
		// A module may read a little above the master: the master compressor and soft ceiling shape their combined peak.
		constexpr double MAX_MODULE_OVER_MASTER_DB = 6.0;

		double decibels(double peak)
		{
			return DB_PER_AMPLITUDE_DECADE * std::log10(std::max(peak, 1e-10));
		}
	}

	bool MeterScaleTest::run()
	{
		const auto settings = ParameterRegistry::defaults();
		Model model;
		auto engine = std::make_unique<Engine>();
		engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
		if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, model) || !engine->updateModel(model))
			return false;
		for (int note : CHORD)
			engine->noteOn(note, DEFAULT_VELOCITY);

		juce::AudioBuffer<float> buffer(RENDER_CHANNELS, RENDER_BLOCK_SIZE);
		double modulePeak = 0.0, masterPeak = 0.0;
		const int blocks = static_cast<int>(DURATION_SECONDS * DEFAULT_SAMPLE_RATE / RENDER_BLOCK_SIZE);
		for (int b = 0; b < blocks; ++b)
		{
			buffer.clear();
			engine->render(buffer);
			for (int m = 0; m < NUM_MODULES; ++m)
				modulePeak = std::max({modulePeak, static_cast<double>(engine->getModulePeakL(m)), static_cast<double>(engine->getModulePeakR(m))});
			masterPeak = std::max({masterPeak, static_cast<double>(engine->getMasterPeakL()), static_cast<double>(engine->getMasterPeakR())});
		}

		const double over = decibels(modulePeak) - decibels(masterPeak);
		const bool ok = modulePeak < 1.0 && over < MAX_MODULE_OVER_MASTER_DB;
		std::printf("[%s] default chord: loudest module meter %.1f dBFS, master meter %.1f dBFS (module %.1f dB over master, need < %.0f; below 0 dBFS)\n",
					ok ? "PASS" : "FAIL", decibels(modulePeak), decibels(masterPeak), over, MAX_MODULE_OVER_MASTER_DB);
		return ok;
	}
}
