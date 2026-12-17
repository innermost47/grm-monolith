// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstdint>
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

		// Advances a free-running phase by `elapsedSeconds`, or reads a tempo-locked phase from transport PPQ.
		// Returns the output in [-depth, depth].
		double advance(const LfoParams &params, double elapsedSeconds, double transportPpq = 0.0, double bpm = 120.0);

	private:
		double phase = 0.0;
		void previewNextValue();
		double chaosVal = 0.0, nextChaos = 0.0;
		std::int64_t lastSyncCycle = 0;
		bool syncCycleInitialized = false;
		std::minstd_rand rng;
		std::uniform_real_distribution<double> chaosDist{-1.0, 1.0};
	};
}
