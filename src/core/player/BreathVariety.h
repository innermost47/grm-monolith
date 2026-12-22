// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <random>

namespace instrument
{
	// How a breath differs from the last ones. No two are alike, yet deep ones come after deep ones: breathing itself
	// breathes. Healthy people keep such a memory over many breaths, with fluctuations that grow as the 0.7th power of their
	// number ("Long-range correlations" of breath-to-breath series, Respiratory Research 5:22, 2004). Three memories, each
	// four times as long as the one before, come close to it.
	class BreathVariety
	{
	public:
		explicit BreathVariety(unsigned seed) : random(seed) {}
		double next(); // for one more breath, of unit variance around 0

	private:
		static constexpr int MEMORIES = 3;
		double slow[MEMORIES] = {};
		std::minstd_rand random;
		std::normal_distribution<double> gauss;
	};
}
