// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/mix/OutputStageTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
#include "core/engine/CoreConstants.hpp"
#include "core/mix/OutputStage.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		constexpr double SR = DEFAULT_SAMPLE_RATE;
		constexpr double TONE_HZ = 200.0;
		constexpr double SECONDS = 1.0;

		std::vector<double> drive(double amplitude)
		{
			instrument::OutputStage stage;
			stage.prepare(SR);
			std::vector<double> out;
			for (int i = 0; i < static_cast<int>(SECONDS * SR); ++i)
			{
				const double x = amplitude * std::sin(2.0 * instrument::PI * TONE_HZ * i / SR);
				double l, r;
				stage.process(x, x, l, r);
				out.push_back(l);
			}
			return out;
		}

		// Amplitude of harmonic h of the tone over the last half second.
		double harmonic(const std::vector<double> &x, int h)
		{
			double re = 0.0, im = 0.0;
			const size_t start = x.size() / 2;
			for (size_t i = start; i < x.size(); ++i)
			{
				re += x[i] * std::cos(2.0 * instrument::PI * TONE_HZ * h * i / SR);
				im += x[i] * std::sin(2.0 * instrument::PI * TONE_HZ * h * i / SR);
			}
			return 2.0 * std::sqrt(re * re + im * im) / static_cast<double>(x.size() - start);
		}
	}

	bool OutputStageTest::run()
	{
		bool ok = true;

		double worst = 0.0;
		for (double db = -40.0; db <= 40.0; db += 5.0)
		{
			for (double v : drive(std::pow(10.0, db / 20.0)))
				worst = std::max(worst, std::abs(v));
		}
		const bool neverClips = worst < instrument::OUTPUT_CEILING && worst < 1.0;
		std::printf("[%s] inputs from -40 to +40 dBFS: highest output %.4f (ceiling %.2f)\n", neverClips ? "PASS" : "FAIL", worst, instrument::OUTPUT_CEILING);
		ok &= neverClips;

		const auto quiet = drive(0.1);
		const double gainDb = 20.0 * std::log10(harmonic(quiet, 1) / 0.1);
		double distortion = 0.0;
		for (int h = 2; h <= 5; ++h)
			distortion += harmonic(quiet, h) * harmonic(quiet, h);
		const double thd = std::sqrt(distortion) / harmonic(quiet, 1);
		const bool transparent = std::abs(gainDb) <= 0.5 && thd < 0.01;
		std::printf("[%s] at -20 dBFS: gain %+.2f dB, THD %.3f %%\n", transparent ? "PASS" : "FAIL", gainDb, 100.0 * thd);
		ok &= transparent;

		const auto hot = drive(1.5);
		const double second = 20.0 * std::log10(harmonic(hot, 2) / harmonic(hot, 1));
		const bool warm = second > -40.0;
		std::printf("[%s] pushed to +3.5 dBFS: second harmonic at %.1f dB (warm, even)\n", warm ? "PASS" : "FAIL", second);
		ok &= warm;

		return ok;
	}
}
