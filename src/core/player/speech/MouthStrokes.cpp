// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/speech/MouthStrokes.h"
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	namespace
	{
		constexpr double SWELLS = 1.15; // a stroke is flat in its middle
		double widthOf(double area) { return 2.0 * std::sqrt(area / PI); }
	}

	void MouthStrokes::put(AirwayShape &mouth, const std::array<MouthStroke, SHUTTERS> &strokes)
	{
		for (const auto &s : strokes)
			if (s.amount > 0.0)
				for (int i = 0; i < AIRWAY_SECTIONS; ++i)
				{
					const double from = i + 0.5 - s.place, x = from / (from < 0.0 ? s.behind : s.ahead), share = s.amount * std::min(1.0, SWELLS * std::exp(-x * x));
					const double wide = widthOf(mouth.area[i]), now = wide + share * (std::min(wide, s.width) - wide);
					mouth.area[i] = 0.25 * PI * now * now;
				}
	}
}
