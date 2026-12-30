// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/room/RoomStereoBalanceTest.h"
#include <cmath>
#include <cstdio>
#include <limits>
#include <random>
#include "core/room/RoomDSP.h"
#include "support/reference/SolvedRoom.h"
#include "support/reference/TestConstants.hpp"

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
		// A tail below the output's resolution (a float's 24-bit mantissa, -144 dB) never reaches the host: what is
		// left there is the rounding of the computation, whose balance means nothing (2 m room at absorption 1:
		// -276 dB, measured on 09/12/2026).
		const double MIN_TAIL_LEVEL_DB = 20.0 * std::log10(static_cast<double>(std::numeric_limits<float>::epsilon()));

		struct StereoEnergy
		{
			double left = 0.0;
			double right = 0.0;
			double tailLeft = 0.0;
			double tailRight = 0.0;
			double balanceDb() const { return 10.0 * std::log10(left / right); }
			double tailBalanceDb() const { return 10.0 * std::log10(tailLeft / tailRight); }
			double tailLevelDb() const { return 10.0 * std::log10((tailLeft + tailRight) / (left + right)); }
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
				room.process(SolvedRoom::firstModule(x * gainL, x * gainR), l, r);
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
				const auto room = SolvedRoom::make(size, absorption);
				const auto centredEnergy = measure(room, 1.0, 1.0);
				const double centred = centredEnergy.balanceDb();
				const double centredTail = centredEnergy.tailBalanceDb();
				const double leftSide = measure(room, 1.0, 0.2).balanceDb();
				const double rightSide = measure(room, 0.2, 1.0).balanceDb();
				const double mirrorError = leftSide + rightSide;

				const bool tailHeard = centredEnergy.tailLevelDb() > MIN_TAIL_LEVEL_DB;
				const bool passed = std::abs(centred) <= MAX_IMBALANCE_DB && (!tailHeard || std::abs(centredTail) <= MAX_TAIL_IMBALANCE_DB) &&
									std::abs(mirrorError) <= MAX_IMBALANCE_DB;
				ok &= passed;
				std::printf("[%s] room %4.0f m, abs %.2f: centred %+6.2f dB (tail %+6.2f, at %+7.1f dB) | left %+6.2f / right %+6.2f dB (mirror %+5.2f)\n",
							passed ? "PASS" : "FAIL", size, absorption, centred, centredTail, centredEnergy.tailLevelDb(), leftSide, rightSide, mirrorError);
			}
		}
		return ok;
	}
}
