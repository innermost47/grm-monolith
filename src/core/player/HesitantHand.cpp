// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/HesitantHand.h"
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"
#include "core/player/HesitationConstants.hpp"

namespace instrument
{
	namespace
	{
		// The further from what was meant, the more the hand holds itself back: it never reaches the edge, nor falls twice at the same place.
		double within(double far)
		{
			const double edge = far < 0.0 ? hesitation::HOLDS_BACK : hesitation::FURTHEST;
			return edge * std::tanh(far / edge);
		}
	}

	double HesitantHand::unsure(double meant)
	{
		const double left = std::clamp(1.0 - meant / hesitation::SURE, 0.0, 1.0);
		return left * left;
	}

	// Its bits are stirred until neighbours have nothing in common (SplitMix64, Steele et al. 2014).
	std::uint64_t HesitantHand::occasion(int key, int module, double ppq, std::uint64_t strokes)
	{
		const std::uint64_t when = ppq >= 0.0 ? static_cast<std::uint64_t>(std::llround(ppq * hesitation::PLACES)) : strokes;
		std::uint64_t x = 0;
		for (const std::uint64_t more : {static_cast<std::uint64_t>(key + 1), static_cast<std::uint64_t>(module), when})
		{
			x += 0x9E3779B97F4A7C15ull + more;
			x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
			x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
			x ^= x >> 31;
		}
		return x;
	}

	void HesitantHand::strike(double meant, double amount, std::uint64_t occasion)
	{
		random.seed(static_cast<unsigned>(occasion % 2147483645u) + 1u);
		gauss.reset();
		blow = std::exp(hesitation::STROKES * amount * unsure(meant) * within(gauss(random)));
		wander = drift = gauss(random);
		phase = std::uniform_real_distribution<double>(0.0, 1.0)(random);
		hold(meant, amount, 0.0);
	}

	void HesitantHand::hold(double meant, double amount, double seconds)
	{
		const double kept = std::exp(-seconds / hesitation::DRIFT_SECONDS);
		wander = kept * wander + std::sqrt(1.0 - kept * kept) * gauss(random);
		drift += -std::expm1(-seconds / hesitation::LIMB_SECONDS) * (wander - drift);
		phase += hesitation::TREMOR_HZ * seconds;
		phase -= std::floor(phase);
		push = std::exp(hesitation::HELD * amount * unsure(meant) * within(drift + hesitation::TREMOR * std::sin(2.0 * PI * phase)));
	}
}
