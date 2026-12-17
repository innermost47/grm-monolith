// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/PanLfoTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <juce_audio_basics/juce_audio_basics.h>
#include "core/CoreConstants.hpp"
#include "core/Engine.h"
#include "core/NetworkSolver.h"
#include "core/PanLaw.h"
#include "core/ParameterRegistry.h"
#include "models/LfoTarget.hpp"
#include "support/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		constexpr float LFO_RATE_HZ = 2.0f;
		constexpr double DURATION_SECONDS = 1.5;
		constexpr double RATIO_TOLERANCE = 0.9;
	}

	static bool swingsBothWays(bool synced)
	{
		auto settings = instrument::ParameterRegistry::defaults();
		settings.values["m1_geom"] = 1.0f;
		settings.values["m2_geom"] = 0.0f;
		settings.values["m1_out_mix"] = 0.7f;
		settings.values["m1_pan"] = 0.0f;
		settings.values["m1_key_spread"] = 0.0f; // isolate the LFO from the keyboard's per-note pan
		settings.values["m1_lfo_target"] = instrument::LfoPan;
		settings.values["m1_lfo_wave"] = LFO_SQUARE_WAVE;
		settings.values["m1_lfo_rate"] = LFO_RATE_HZ;
		settings.values["m1_lfo_depth"] = 1.0f;
		settings.values["m1_lfo_sync"] = synced ? 1.0f : 0.0f;

		instrument::Model model;
		auto engine = std::make_unique<instrument::Engine>();
		engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
		if (!instrument::NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, model) || !engine->updateModel(model))
			return false;
		engine->noteOn(57, 1.0f);

		// Module meters are taken before the room, so they show the pan law alone.
		juce::AudioBuffer<float> buffer(RENDER_CHANNELS, RENDER_BLOCK_SIZE);
		const int blocks = static_cast<int>(DURATION_SECONDS * DEFAULT_SAMPLE_RATE / RENDER_BLOCK_SIZE);
		double maxRatio = 0.0;
		double minRatio = 1.0e9;
		for (int b = 0; b < blocks; ++b)
		{
			buffer.clear();
			engine->render(buffer);
			const double peakL = engine->getModulePeakL(0);
			const double peakR = engine->getModulePeakR(0);
			if (peakL <= 0.0 || peakR <= 0.0)
				continue;
			maxRatio = std::max(maxRatio, peakL / peakR);
			minRatio = std::min(minRatio, peakL / peakR);
		}

		double leftL, leftR, rightL, rightR;
		instrument::PanLaw::gains(-instrument::LFO_PAN_DEPTH, leftL, leftR);
		instrument::PanLaw::gains(instrument::LFO_PAN_DEPTH, rightL, rightR);
		const double expectedLeft = leftL / leftR;
		const double expectedRight = rightL / rightR;

		std::printf("module 1 L/R peak ratio per block: %.3f .. %.3f (pan law at -/+%.1f: %.3f / %.3f)\n",
					minRatio, maxRatio, instrument::LFO_PAN_DEPTH, expectedLeft, expectedRight);

		const bool reachesLeft = maxRatio >= RATIO_TOLERANCE * expectedLeft;
		const bool reachesRight = minRatio <= expectedRight / RATIO_TOLERANCE;
		std::printf("[%s] LFO swings the module to the left\n", reachesLeft ? "PASS" : "FAIL");
		std::printf("[%s] LFO swings the module to the right\n", reachesRight ? "PASS" : "FAIL");
		return reachesLeft && reachesRight;
	}

	bool PanLfoTest::run()
	{
		// A stopped transport must still clock tempo-synced live keyboard notes.
		return swingsBothWays(false) && swingsBothWays(true);
	}
}
