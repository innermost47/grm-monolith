// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/feel/GaitEar.h"
#include <algorithm>
#include <cmath>
#include "core/feel/FeelConstants.hpp"
#include "core/feel/MirrorConstants.hpp"

namespace instrument
{
	double GaitEar::plain(double secondsPerQuarter)
	{
		double unit = 0.5;
		while (unit * secondsPerQuarter < mirror::SHORTEST)
			unit *= 2.0;
		while (unit * secondsPerQuarter > mirror::LONGEST)
			unit *= 0.5;
		return unit;
	}

	double GaitEar::listen(const FeelFigure &heard, double bar, double now, double secondsPerQuarter)
	{
		std::array<double, FeelFigure::KEPT> apart;
		for (const double window : {bar, 2.0 * bar}) // slow, he needs more than a bar to say it
		{
			int count = 0;
			double before = -1.0e9;
			heard.between(now - window - 1.0e-3, now - 1.0e-3, [&](const FigureStroke &one)
			{
				const double gap = one.quarter - before;
				if (one.doubtful || gap * secondsPerQuarter < feel::TOGETHER)
					return;
				if (before > -1.0e8)
					apart[static_cast<std::size_t>(count++)] = gap;
				before = one.quarter;
			});
			if (before < -1.0e8 && window > bar)
				return SILENT;
			if (count < mirror::FEW)
				continue;
			const auto middle = apart.begin() + count / 2;
			std::nth_element(apart.begin(), middle, apart.begin() + count);
			const double unit = plain(secondsPerQuarter), speed = std::log2(unit / *middle);
			if (speed > -mirror::RETURNS)
				return speed;
			// Slow, and not only full of holes: with some strokes as close as before, he still feels the same pulse.
			const auto quick = apart.begin() + count / 4;
			std::nth_element(apart.begin(), quick, apart.begin() + count);
			const double quickest = std::log2(unit / *quick);
			return quickest <= -mirror::CHANGES ? speed : std::abs(quickest) <= mirror::RETURNS ? 0.0 : UNCLEAR;
		}
		return UNCLEAR;
	}
}
