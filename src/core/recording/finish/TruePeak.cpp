// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/recording/finish/TruePeak.h"
#include <algorithm>
#include <cmath>

namespace instrument
{
	namespace
	{
		constexpr double PI = 3.14159265358979323846, SHAPE = 7.0; // of Kaiser's window
		double bessel(double x)
		{
			double sum = 1.0, term = 1.0;
			for (int k = 1; k < 40; ++k)
				sum += term *= (0.5 * x / k) * (0.5 * x / k);
			return sum;
		}
	}

	TruePeak::TruePeak()
	{
		for (int b = 0; b < BETWEEN; ++b)
		{
			auto &curve = curves[static_cast<std::size_t>(b)];
			const double place = TAPS / 2 - 1 + (b + 1) / static_cast<double>(BETWEEN + 1);
			double sum = 0.0, all = 0.0;
			std::array<double, TAPS> exact{};
			for (int i = 0; i < TAPS; ++i)
			{
				const double x = i - place, part = x / (TAPS / 2);
				sum += exact[static_cast<std::size_t>(i)] = std::sin(PI * x) / (PI * x) * bessel(SHAPE * std::sqrt(std::max(0.0, 1.0 - part * part))) / bessel(SHAPE);
			}
			for (int i = 0; i < TAPS; ++i)
			{
				const double value = exact[static_cast<std::size_t>(i)] / sum;
				curve[static_cast<std::size_t>(i)] = static_cast<float>(value);
				all += std::abs(value);
			}
			bound = std::max(bound, static_cast<float>(all));
		}
	}

	void TruePeak::find(const float *sound, int frames, float *highest) const
	{
		for (int i = 0; i < frames; ++i)
		{
			const float *from = sound + i; // the oldest of the frames that are read
			float most = std::max(highest[i], std::abs(from[TAPS - 1 - BEHIND]));
			for (const auto &curve : curves)
			{
				float value = 0.0f;
				for (int t = 0; t < TAPS; ++t)
					value += curve[static_cast<std::size_t>(t)] * from[t];
				most = std::max(most, std::abs(value));
			}
			highest[i] = most;
		}
	}
}
