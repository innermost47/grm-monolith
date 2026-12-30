// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/measure/PitchDetector.h"
#include <cmath>

namespace grmtest
{
	double PitchDetector::detect(const std::vector<double> &x, double sampleRate, double expected)
	{
		const int minLag = static_cast<int>(sampleRate / (expected * 1.5));
		const int maxLag = static_cast<int>(sampleRate / (expected / 1.5));
		const int n = static_cast<int>(x.size()) - maxLag - 1;
		if (n <= 0)
			return 0.0;

		auto correlation = [&](int lag)
		{
			double sum = 0.0, e0 = 0.0, e1 = 0.0;
			for (int i = 0; i < n; ++i)
			{
				sum += x[i] * x[i + lag];
				e0 += x[i] * x[i];
				e1 += x[i + lag] * x[i + lag];
			}
			return sum / std::sqrt(e0 * e1 + 1e-30);
		};

		int best = minLag;
		double bestValue = -2.0;
		for (int lag = minLag; lag <= maxLag; ++lag)
		{
			const double c = correlation(lag);
			if (c > bestValue)
			{
				bestValue = c;
				best = lag;
			}
		}

		// Parabolic interpolation around the peak.
		const double left = correlation(best - 1), right = correlation(best + 1);
		const double denominator = left - 2.0 * bestValue + right;
		const double shift = denominator != 0.0 ? 0.5 * (left - right) / denominator : 0.0;
		return sampleRate / (best + shift);
	}
}
