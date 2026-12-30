// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/exciters/PluckExciter.h"
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	namespace
	{
		double between(double soft, double hard, double hardness)
		{
			return soft * std::pow(hard / soft, std::clamp(hardness, 0.0, 1.0));
		}
	}

	// The released static deflection F / (M w^2) gives a velocity F / (M w): F = J w matches a strike of impulse J.
	void PluckExciter::retune(const ExcitationContext &c)
	{
		peakForce = c.force * c.velocity * STRIKE_IMPULSE_SECONDS * 2.0 * PI * c.frequency;
	}

	void PluckExciter::noteOn(const ExcitationContext &c)
	{
		retune(c);
		pushSamples = std::max(1, static_cast<int>(between(PLUCK_PUSH_SOFT_SECONDS, PLUCK_PUSH_HARD_SECONDS, c.hardness) * c.sampleRate));
		releaseLength = c.pick.release * c.sampleRate;
		releaseSamples = releaseLength > 0.0 ? static_cast<int>(std::ceil(releaseLength))
			: std::max(1, static_cast<int>(between(PLUCK_RELEASE_SOFT_SECONDS, PLUCK_RELEASE_HARD_SECONDS, c.hardness) * c.sampleRate));
		index = 0;
	}

	// Smooth push (raised cosine) then a half-cosine release.
	double PluckExciter::next(const DrivePoint &)
	{
		if (!isActive())
			return 0.0;
		const int i = index++;
		if (i < pushSamples)
			return peakForce * 0.5 * (1.0 - std::cos(PI * (i + 1.0) / pushSamples));
		if (releaseLength > 0.0)
		{
			// Integrate each cell, including the fractional cell at separation.
			const double step = 0.5 * PI / releaseLength;
			const double start = i - pushSamples;
			return peakForce * (std::sin(step * std::min(releaseLength, start + 1.0)) - std::sin(step * start)) / step;
		}
		const double t = (i - pushSamples + 1.0) / releaseSamples;
		return peakForce * 0.5 * (1.0 + std::cos(PI * t));
	}
}
