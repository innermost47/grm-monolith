// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <random>
#include "models/LfoParams.hpp"

namespace instrument
{
	// Low-frequency oscillator evaluated at control rate. Each instance owns its random generator
	// (chaos wave), so instances never share state and never allocate.
	class LfoGenerator
	{
	public:
		void seed(unsigned value);
		void reset();

		static bool isActive(const LfoParams &params);

		// Advances the phase by `elapsedSeconds` and returns the output in [-depth, depth].
		double advance(const LfoParams &params, double elapsedSeconds);

	private:
		double phase = 0.0;
		double chaosVal = 0.0;
		std::minstd_rand rng;
		std::uniform_real_distribution<double> chaosDist{-1.0, 1.0};
	};
}
