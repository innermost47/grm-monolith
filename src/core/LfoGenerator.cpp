// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/LfoGenerator.h"
#include <cmath>
#include <random>
#include "core/CoreConstants.hpp"

namespace instrument
{
	void LfoGenerator::reset()
	{
		phase = 0.0;
		chaosVal = 0.0;
	}

	double LfoGenerator::tick(const LfoParams &p, double dt)
	{
		if (p.target == 0 || p.depth <= LFO_MIN_DEPTH)
			return 0.0;

		phase += p.rate * dt;
		if (phase >= 1.0)
			phase -= 1.0;

		double val = 0.0;
		switch (p.wave)
		{
		case 0:
			val = std::sin(phase * 2.0 * PI);
			break;
		case 1:
			val = 2.0 * std::abs(2.0 * phase - 1.0) - 1.0;
			break;
		case 2:
			val = 2.0 * (phase - 0.5);
			break;
		case 3:
			val = (phase < 0.5) ? 1.0 : -1.0;
			break;
		case 4:
		{
			static std::mt19937 rng(LFO_CHAOS_SEED);
			static std::uniform_real_distribution<double> dist(-1.0, 1.0);
			if (phase < p.rate * dt)
				chaosVal = dist(rng);
			val = chaosVal;
			break;
		}
		default:
			break;
		}

		return val * p.depth;
	}
}
