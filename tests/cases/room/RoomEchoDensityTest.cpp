// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/room/RoomEchoDensityTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
#include "core/engine/CoreConstants.hpp"
#include "core/room/RoomDSP.h"
#include "support/reference/SolvedRoom.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		constexpr double WINDOW_SECONDS = 0.02; // Abel & Huang's sliding window
		constexpr double FROM_SECONDS = 0.1;
		constexpr double TO_SECONDS = 0.3;
		// Measured on 08/12/2026 with the 16-line network and its input diffusion: lowest 0.83-0.92, mean 0.98-1.01 in
		// every room size. The former 4-line network gave separate echoes (220 reflections/s at 200-300 ms in 50 m).
		constexpr double MIN_DENSITY = 0.75;
		constexpr double ABSORPTION = 0.25;
		constexpr double SIZES[] = {2.0, 8.0, 20.0, 50.0};

		// Wet impulse response of the left channel (direct path removed).
		std::vector<double> impulseResponse(double size, double seconds)
		{
			const auto config = SolvedRoom::lateOnly(SolvedRoom::make(size, ABSORPTION));
			instrument::RoomDSP room;
			room.applyConfig(config);
			room.prepare(DEFAULT_SAMPLE_RATE);
			std::vector<double> h;
			const int n = static_cast<int>(seconds * DEFAULT_SAMPLE_RATE);
			for (int i = 0; i < n; ++i)
			{
				double l, r;
				room.process(SolvedRoom::firstModule(i == 0 ? 1.0 : 0.0, i == 0 ? 1.0 : 0.0), l, r);
				h.push_back(l);
			}
			return h;
		}

		// Normalised echo density of the window centred on `centre`: share of samples beyond one standard deviation
		// (Hann-weighted), over the share a Gaussian has, erfc(1 / sqrt 2).
		double echoDensity(const std::vector<double> &h, int centre, int half)
		{
			double weightSum = 0.0, energy = 0.0;
			std::vector<double> w(static_cast<size_t>(2 * half + 1));
			for (int k = -half; k <= half; ++k)
			{
				w[static_cast<size_t>(k + half)] = 0.5 * (1.0 + std::cos(instrument::PI * k / (half + 1)));
				weightSum += w[static_cast<size_t>(k + half)];
			}
			for (int k = -half; k <= half; ++k)
			{
				const double x = h[static_cast<size_t>(centre + k)];
				energy += w[static_cast<size_t>(k + half)] / weightSum * x * x;
			}
			const double sigma = std::sqrt(energy);
			double beyond = 0.0;
			for (int k = -half; k <= half; ++k)
			{
				if (std::abs(h[static_cast<size_t>(centre + k)]) > sigma)
					beyond += w[static_cast<size_t>(k + half)] / weightSum;
			}
			return beyond / std::erfc(1.0 / std::sqrt(2.0));
		}
	}

	bool RoomEchoDensityTest::run()
	{
		const int half = static_cast<int>(WINDOW_SECONDS * DEFAULT_SAMPLE_RATE / 2.0);
		const int from = static_cast<int>(FROM_SECONDS * DEFAULT_SAMPLE_RATE);
		const int to = static_cast<int>(TO_SECONDS * DEFAULT_SAMPLE_RATE);
		bool ok = true;
		for (double size : SIZES)
		{
			const auto h = impulseResponse(size, TO_SECONDS + WINDOW_SECONDS);
			double sum = 0.0, lowest = 1e9;
			int count = 0;
			for (int c = from; c < to; c += half)
			{
				const double d = echoDensity(h, c, half);
				sum += d;
				lowest = std::min(lowest, d);
				++count;
			}
			const double mean = sum / count;
			const bool passed = lowest >= MIN_DENSITY;
			ok &= passed;
			std::printf("    [%s] room %4.0f m: echo density %.0f-%.0f ms  mean %.2f  lowest %.2f (need >= %.2f)\n", passed ? "ok" : "FAIL",
						size, FROM_SECONDS * 1000.0, TO_SECONDS * 1000.0, mean, lowest, MIN_DENSITY);
		}
		return ok;
	}
}
