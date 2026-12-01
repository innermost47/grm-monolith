// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/RoomStereoBalanceTest.h"
#include <cmath>
#include <cstdio>
#include <random>
#include "core/NetworkSolver.h"
#include "core/ParameterRegistry.h"
#include "core/RoomDSP.h"
#include "support/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		constexpr double DURATION_SECONDS = 3.0;
		constexpr double BURST_SECONDS = 0.05;
		constexpr double MAX_IMBALANCE_DB = 1.0;
		constexpr float ROOM_SIZES[] = {2.0f, 8.0f, 20.0f, 50.0f};
		constexpr float ABSORPTIONS[] = {0.05f, 0.25f, 1.0f};

		constexpr double TAIL_START_SECONDS = 0.3;
		// The tail of large, dead rooms holds only a handful of discrete echoes after TAIL_START_SECONDS,
		// so its balance fluctuates more than the full-response balance; the bias it guards against was 1-3.5 dB.
		constexpr double MAX_TAIL_IMBALANCE_DB = 1.5;

		struct StereoEnergy
		{
			double left = 0.0;
			double right = 0.0;
			double tailLeft = 0.0;
			double tailRight = 0.0;
			double balanceDb() const { return 10.0 * std::log10(left / right); }
			double tailBalanceDb() const { return 10.0 * std::log10(tailLeft / tailRight); }
		};

		// Feeds a noise burst with the given input gains and returns the output energy of each channel.
		StereoEnergy measure(const instrument::RoomConfig &config, double gainL, double gainR)
		{
			instrument::RoomDSP room;
			room.applyConfig(config);
			room.prepare(DEFAULT_SAMPLE_RATE);

			std::mt19937 rng(42);
			std::uniform_real_distribution<double> noise(-1.0, 1.0);
			const int total = static_cast<int>(DURATION_SECONDS * DEFAULT_SAMPLE_RATE);
			const int burst = static_cast<int>(BURST_SECONDS * DEFAULT_SAMPLE_RATE);
			const int tailStart = static_cast<int>(TAIL_START_SECONDS * DEFAULT_SAMPLE_RATE);

			StereoEnergy energy;
			for (int i = 0; i < total; ++i)
			{
				const double x = i < burst ? noise(rng) : 0.0;
				double l, r;
				room.process(x * gainL, x * gainR, l, r);
				energy.left += l * l;
				energy.right += r * r;
				if (i >= tailStart)
				{
					energy.tailLeft += l * l;
					energy.tailRight += r * r;
				}
			}
			return energy;
		}
	}

	bool RoomStereoBalanceTest::run()
	{
		bool ok = true;
		for (float size : ROOM_SIZES)
		{
			for (float absorption : ABSORPTIONS)
			{
				auto settings = instrument::ParameterRegistry::defaults();
				settings.values["coup_room"] = size;
				settings.values["coup_absorp"] = absorption;
				instrument::Model model;
				instrument::NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, model);

				const auto centredEnergy = measure(model.room, 1.0, 1.0);
				const double centred = centredEnergy.balanceDb();
				const double centredTail = centredEnergy.tailBalanceDb();
				const double leftSide = measure(model.room, 1.0, 0.2).balanceDb();
				const double rightSide = measure(model.room, 0.2, 1.0).balanceDb();
				const double mirrorError = leftSide + rightSide;

				const bool passed = std::abs(centred) <= MAX_IMBALANCE_DB && std::abs(centredTail) <= MAX_TAIL_IMBALANCE_DB &&
									std::abs(mirrorError) <= MAX_IMBALANCE_DB;
				ok &= passed;
				std::printf("[%s] room %4.0f m, abs %.2f: centred %+6.2f dB (tail %+6.2f) | left %+6.2f / right %+6.2f dB (mirror %+5.2f)\n",
							passed ? "PASS" : "FAIL", size, absorption, centred, centredTail, leftSide, rightSide, mirrorError);
			}
		}
		return ok;
	}
}
