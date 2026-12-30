// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/strings/Meend.h"
#include "core/strings/MeendConstants.hpp"
#include <algorithm>
#include <cmath>

namespace instrument
{
	namespace
	{
		double slanted(double segment, double pull) { return std::hypot(segment, pull); }
	}

	double Meend::duration(const MeendTiming &timing, double travel, double spacing)
	{
		if (timing.manual > 0.0)
			return timing.manual;
		// Closed-form evaluation of the solved time scale, with no lookahead.
		const double scale = travel >= 0.0 ? timing.up : timing.down;
		const double seconds = std::sqrt(scale * std::abs(travel) * spacing);
		return std::clamp(std::min(seconds, spacing), meend::MIN_MS / 1000.0, meend::MAX_MS / 1000.0);
	}

	double Meend::progress(const MeendTiming &timing, double phase)
	{
		// Flash & Hogan (1985), minimum jerk between two stationary positions.
		const double u = std::clamp(phase, 0.0, 1.0);
		return std::clamp(u * u * u * (timing.cubic + u * (timing.quintic * u - timing.quartic)), 0.0, 1.0);
	}

	double Meend::tensionRatio(const MeendLaw &law, double pull)
	{
		if (law.kind == MeendKind::Press)
			return 1.0 + law.stiffness * 2.0 * (slanted(0.5 * law.behind, pull) - 0.5 * law.behind) / (law.speaking + law.behind);
		const double elongation = slanted(law.speaking, pull) - law.speaking + slanted(law.behind, pull) - law.behind;
		return 1.0 + law.stiffness * elongation / (law.speaking + law.behind);
	}

	double Meend::lengthRatio(const MeendLaw &law, double pull)
	{
		return law.kind == MeendKind::Press ? 1.0 : slanted(law.speaking, pull) / law.speaking;
	}

	double Meend::pitchRatio(const MeendLaw &law, double pull)
	{
		return std::sqrt(tensionRatio(law, pull)) / lengthRatio(law, pull);
	}

	double Meend::fractionForRatio(const MeendLaw &law, double ratio)
	{
		if (law.reach <= 0.0 || ratio < 1.0)
			return -1.0;
		if (ratio == 1.0)
			return 0.0;
		const double limit = pitchRatio(law, law.reach);
		if (std::abs(ratio - limit) <= meend::RATIO_TOLERANCE)
			return 1.0;
		if (ratio > limit)
			return -1.0;
		// Bounded scalar inversion of the GRM relation, once per keyboard event.
		double low = 0.0, high = 1.0;
		for (int i = 0; i < 32; ++i)
		{
			const double mid = (low + high) * 0.5;
			(pitchRatio(law, mid * law.reach) < ratio ? low : high) = mid;
		}
		return (low + high) * 0.5;
	}

	double Meend::fingerForce(const MeendLaw &law, double pull)
	{
		return tensionRatio(law, pull) * (pull / slanted(law.speaking, pull) + pull / slanted(law.behind, pull));
	}
}
