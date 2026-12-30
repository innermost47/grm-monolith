// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/mix/MultiOutputTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include "core/engine/CoreConstants.hpp"
#include "core/engine/Engine.h"
#include "core/bodies/NetworkSolver.h"
#include "core/modules/ParameterRegistry.h"
#include "models/mix/OutputBuses.hpp"
#include "support/reference/TestConstants.hpp"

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
			std::vector<float> stems[instrument::NUM_MODULES];
			double stemPeak[instrument::NUM_MODULES] = {};
		};

		// Module 1 a string, module 2 a plate, modules 3 and 4 silent; a chord on both.
		// `rooms`: whether each separate output has its room ready, as in a host.
		Render render(bool withStems, bool rooms = false, const std::vector<std::pair<std::string, float>> &overrides = {},
					  float velocity = 1.0f)
		{
			auto settings = instrument::ParameterRegistry::defaults();
			settings.values["m1_geom"] = 1.0f;
			settings.values["m2_geom"] = 5.0f;
			settings.values["m3_geom"] = 0.0f;
			settings.values["m4_geom"] = 0.0f;
			for (const auto &[id, value] : overrides)
				settings.values.at(id) = value;
			instrument::Model model;
			auto engine = std::make_unique<instrument::Engine>();
			engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE, rooms ? (1u << instrument::NUM_MODULES) - 1 : 0u);
			Render result;
			if (!instrument::NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, model) || !engine->updateModel(model))
				return result;
			for (int note : {48, 55, 60, 64})
				engine->noteOn(note, velocity);

			std::vector<float> channels[CHANNELS];
			for (auto &c : channels)
				c.assign(RENDER_BLOCK_SIZE, 0.0f);
			instrument::OutputBuses buses;
			buses.mainLeft = channels[0].data();
			buses.mainRight = channels[1].data();
			for (int m = 0; m < instrument::NUM_MODULES && withStems; ++m)
			{
				buses.placeLeft[m] = channels[2 + 2 * m].data();
				buses.placeRight[m] = channels[3 + 2 * m].data();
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
					for (int i = 0; i < RENDER_BLOCK_SIZE; ++i)
						for (int ch = 0; ch < 2; ++ch)
							result.stems[m].push_back(channels[2 + 2 * m + ch][static_cast<size_t>(i)]);
				for (int m = 0; m < instrument::NUM_MODULES && withStems; ++m)
					for (int ch = 0; ch < 2; ++ch)
						for (float x : channels[2 + 2 * m + ch])
							result.stemPeak[m] = std::max(result.stemPeak[m], static_cast<double>(std::abs(x)));
			}
			return result;
		}

		// RMS of a - b over the RMS of b.
		double difference(const std::vector<float> &a, const std::vector<float> &b)
		{
			double error = 0.0, energy = 0.0;
			for (size_t i = 0; i < b.size(); ++i)
			{
				error += std::pow(static_cast<double>(a[i]) - b[i], 2.0);
				energy += std::pow(static_cast<double>(b[i]), 2.0);
			}
			return std::sqrt(error / std::max(energy, 1e-30));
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

		// In the room, the separate outputs add up to the main mix. Played softly: the output stages are then linear.
		const auto check = [&](bool condition, const char *what, double value)
		{
			std::printf("    [%s] %s (%.5f)\n", condition ? "ok" : "FAIL", what, value);
			ok &= condition;
		};
		constexpr double LINEAR = 0.01;
		constexpr float SOFT = 0.1f;
		for (const float keyed : {0.0f, 1.0f})
		{
			const std::vector<std::pair<std::string, float>> dry{{instrument::ROOM_KEY_ID, keyed}, {"coup_level", -12.0f}};
			auto wet = dry;
			wet.push_back({"m1_stem_room", 1.0f});
			wet.push_back({"m2_stem_room", 1.0f});
			const auto unprepared = render(true, false, dry, SOFT), separate = render(true, true, dry, SOFT), roomy = render(true, true, wet, SOFT);
			auto sum = roomy.stems[0];
			for (size_t i = 0; i < sum.size(); ++i)
				sum[i] += roomy.stems[1][i];
			std::printf("  %s\n", keyed > 0.0f ? "Key Distance" : "manual distances");
			check(difference(sum, roomy.main) < LINEAR, "the outputs in the room add up to the main mix", difference(sum, roomy.main));
			check(difference(separate.stems[0], unprepared.stems[0]) < 1e-5, "a dry output is unchanged", difference(separate.stems[0], unprepared.stems[0]));
			check(difference(roomy.stems[0], separate.stems[0]) > 0.1, "the room is heard on it", difference(roomy.stems[0], separate.stems[0]));
			check(roomy.main == unprepared.main, "the main mix does not depend on it", difference(roomy.main, unprepared.main));
		}
		return ok;
	}
}
