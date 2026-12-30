// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/gestures/PanLfoTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <juce_audio_basics/juce_audio_basics.h>
#include "core/engine/CoreConstants.hpp"
#include "core/engine/Engine.h"
#include "core/bodies/NetworkSolver.h"
#include "core/mix/PanLaw.h"
#include "core/modules/ParameterRegistry.h"
#include "models/gestures/LfoTarget.hpp"
#include "support/reference/TestConstants.hpp"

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

		auto model = std::make_unique<instrument::Model>();
		auto engine = std::make_unique<instrument::Engine>();
		engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
		if (!instrument::NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model) || !engine->updateModel(*model))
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

	static bool distanceMoves()
	{
		using namespace instrument;
		auto settings = ParameterRegistry::defaults();
		settings.values[ROOM_ON_ID] = 0.0f;
		settings.values["m1_distance"] = 2.0f;
		settings.values["m1_lfo_target"] = LfoDistance;
		settings.values["m1_lfo_depth"] = 1.0f;
		settings.values["m1_lfo_rate"] = LFO_RATE_HZ;
		auto model = std::make_unique<Model>();
		if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model) || !(model->gestures.movingPlaces & 1u))
			return false;
		auto mix = std::make_unique<Mixdown>();
		mix->prepare(DEFAULT_SAMPLE_RATE, 0);
		mix->configure(*model);
		mix->landFaders();
		float l = 0, r = 0;
		OutputBuses out{&l, &r};
		ModuleSignals tone{};
		float low = 1.0f, high = 0.0f, peak = 0.0f;
		for (int n = 0; n < DEFAULT_SAMPLE_RATE; ++n)
		{
			const double seconds = n / DEFAULT_SAMPLE_RATE;
			tone.source[0] = tone.left[0] = tone.right[0] = 0.1 * std::sin(2.0 * PI * 440.0 * seconds);
			mix->moveSources(*model, 2.0 * seconds, 120.0, 4.0);
			mix->advance();
			mix->mix(tone, {}, {}, out, 0);
			peak = std::max(peak, std::abs(l));
			if ((n + 1) % RENDER_BLOCK_SIZE == 0)
			{
				if (seconds > 0.25)
				{
					low = std::min(low, peak);
					high = std::max(high, peak);
				}
				peak = 0.0f;
			}
		}
		const bool moves = low > 0.0f && high > 1.5f * low && model->modules[0].distance == 2.0;
		std::printf("[%s] distance changes the direct sound without writing the knob\n", moves ? "PASS" : "FAIL");
		return moves;
	}

	static bool reflectionsMove()
	{
		using namespace instrument;
		auto settings = ParameterRegistry::defaults();
		settings.values[ROOM_ON_ID] = 1.0f;
		settings.values["m1_distance"] = 2.0f;
		settings.values["m1_lfo_target"] = LfoDistance;
		settings.values["m1_lfo_depth"] = 1.0f;
		auto model = std::make_unique<Model>();
		if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model) || !(model->roomKeys.moving & 1u))
			return false;
		RoomKeyRenderer paths;
		paths.prepare(DEFAULT_SAMPLE_RATE);
		paths.configure(model->roomKeys);
		ImageTap nearWall[ROOM_IMAGE_SOURCES]{}, farWall[ROOM_IMAGE_SOURCES]{};
		paths.move(0, 1.0, DEFAULT_SAMPLE_RATE / SPEED_OF_SOUND, nearWall);
		paths.move(0, 2.0, 2.0 * DEFAULT_SAMPLE_RATE / SPEED_OF_SOUND, farWall);
		bool moved = false;
		for (int i = 0; i < ROOM_IMAGE_SOURCES; ++i)
			moved |= std::abs(nearWall[i].length - farWall[i].length) > 1.0;
		std::printf("[%s] the first reflections travel with the source\n", moved ? "PASS" : "FAIL");
		return moved;
	}

	bool PanLfoTest::run()
	{
		// A stopped transport must still clock tempo-synced live keyboard notes.
		return distanceMoves() && reflectionsMove() && swingsBothWays(false) && swingsBothWays(true);
	}
}
