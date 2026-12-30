// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "light/OrnamentFigure.h"
#include <algorithm>
#include <cmath>
#include "core/bodies/Bessel.h"
#include "light/StrongModes.h"

namespace instrument::light
{
	namespace
	{
		constexpr double ACROSS = 9.0, BEND = 0.6;			   // waves from the centre to the rim for the lowest mode, and how they tighten with pitch
		constexpr double OUTWARDS = 0.55, FINENESS = 0.35;	   // what a mode with more branches gains: further out, and louder
		constexpr int FEWEST = 3, MANY = 9, CIRCLES = 3, POINTS = 72;
	}

	OrnamentFigure::OrnamentFigure(const std::array<float, PITCHES> &resting, double mouth, std::size_t count)
	{
		const auto modes = StrongModes::of(resting, count);
		if (modes.empty())
			return;
		double all = 0.0, bright = 0.0;
		for (const auto &mode : modes)
		{
			all += mode.level;
			bright += mode.level * mode.ratio;
		}
		symmetry = std::clamp(static_cast<int>(std::lround(bright / all)) + 2, FEWEST, MANY);
		field.assign(RADII * ANGLES, 0.0f);
		for (std::size_t i = 0; i < modes.size(); ++i)
		{
			const int n = i == 0 ? 0 : symmetry * (static_cast<int>(i) % CIRCLES + 1);
			const double waves = ACROSS * std::pow(modes[i].ratio, BEND) + OUTWARDS * n, weight = modes[i].level * (1.0 + FINENESS * std::sqrt(n));
			for (int r = 0; r < RADII; ++r)
			{
				const double wave = weight * Bessel::firstKind(n, waves * r / (RADII - 1.0), POINTS);
				for (int a = 0; a < ANGLES; ++a)
					field[static_cast<std::size_t>(r * ANGLES + a)] += static_cast<float>(wave * std::cos(n * PI * a / (symmetry * (ANGLES - 1.0))));
			}
		}
		float most = 0.0f;
		for (int i = static_cast<int>(mouth * RADII) * ANGLES; i < static_cast<int>(OUTER * RADII) * ANGLES; ++i)
			most = std::max(most, std::abs(field[static_cast<std::size_t>(i)]));
		if (most > 0.0f)
			for (auto &one : field)
				one /= most;
	}

	float OrnamentFigure::at(double radius, double angle) const
	{
		const double half = PI / symmetry, turned = std::abs(std::remainder(angle, 2.0 * half));
		const double r = std::clamp(radius, 0.0, 1.0) * (RADII - 1), a = std::min(turned / half, 1.0) * (ANGLES - 1);
		const int r0 = std::min(static_cast<int>(r), RADII - 2), a0 = std::min(static_cast<int>(a), ANGLES - 2);
		const float up = static_cast<float>(r - r0), along = static_cast<float>(a - a0);
		const auto *from = field.data() + r0 * ANGLES + a0, *to = from + ANGLES;
		return (1.0f - up) * (from[0] + along * (from[1] - from[0])) + up * (to[0] + along * (to[1] - to[0]));
	}
}
