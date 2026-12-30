// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/measure/LevelStatistics.h"
#include <cmath>
#include <complex>
#include <juce_audio_basics/juce_audio_basics.h>

namespace grmtest
{
	namespace
	{
		constexpr double PI = 3.14159265358979323846;
		constexpr double SCHROEDER_CORRELATION_CONSTANT = 2.2; // rho(df) = 1 / (1 + (df T60 / 2.2)^2)
		constexpr double DB_PER_NEPER_OF_POWER = 4.342944819032518; // 10 / ln 10
		constexpr int GRID_STEPS_PER_CENTRE = 1000;
		constexpr double ASYMPTOTIC_TRIGAMMA_FROM = 6.0;

		// Trigamma psi'(k): the variance of ln of a gamma variable of shape k. Recurrence up to the asymptotic series.
		double trigamma(double k)
		{
			double sum = 0.0;
			for (; k < ASYMPTOTIC_TRIGAMMA_FROM; k += 1.0)
				sum += 1.0 / (k * k);
			const double inv = 1.0 / k, inv2 = inv * inv;
			return sum + inv + 0.5 * inv2 + inv * inv2 * (1.0 / 6.0 - inv2 * (1.0 / 30.0 - inv2 / 42.0));
		}
	}

	double LevelStatistics::statisticalBandwidth(double sampleRate, double centreHz, double q)
	{
		const auto filter = juce::IIRCoefficients::makeBandPass(sampleRate, centreHz, q);
		double c[5];
		for (int i = 0; i < 5; ++i)
			c[i] = filter.coefficients[i];
		const double step = centreHz / GRID_STEPS_PER_CENTRE;
		double sum = 0.0, sumSquares = 0.0;
		for (double f = 0.5 * step; f < 0.5 * sampleRate; f += step)
		{
			const std::complex<double> z1 = std::polar(1.0, -2.0 * PI * f / sampleRate);
			const std::complex<double> z2 = z1 * z1;
			const double power = std::norm((c[0] + c[1] * z1 + c[2] * z2) / (1.0 + c[3] * z1 + c[4] * z2));
			const double twice = power * power;
			sum += twice * step;
			sumSquares += twice * twice * step;
		}
		return sum * sum / sumSquares;
	}

	double LevelStatistics::relativeVariance(double bandwidthHz, double reverbTime)
	{
		const double x = bandwidthHz * reverbTime / SCHROEDER_CORRELATION_CONSTANT;
		return 2.0 * std::atan(x) / x - std::log1p(x * x) / (x * x);
	}

	double LevelStatistics::levelDeviationDb(double relativeVariance)
	{
		return DB_PER_NEPER_OF_POWER * std::sqrt(trigamma(1.0 / relativeVariance));
	}
}
