// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/StrokeParts.h"
#include <algorithm>
#include <cmath>
#include "core/GrooveConstants.hpp"

namespace instrument
{
	StrokeParts::StrokeParts(const StrokeSpot *spots, int howMany, const SeededChance &chance) : count(std::min(howMany, MOST))
	{
		if (count <= 0)
			return;
		std::copy(spots, spots + count, sorted.begin());
		std::sort(sorted.begin(), sorted.begin() + count, [](const StrokeSpot &a, const StrokeSpot &b) { return a.landing != b.landing ? a.landing < b.landing : a.key < b.key; });
		enum { OtherDeep, WhichDeep, Open, Light };
		const double low = sorted.front().landing, span = sorted[static_cast<std::size_t>(count - 1)].landing - low;
		int deeps = 1;
		while (deeps < count && sorted[static_cast<std::size_t>(deeps)].landing <= low + groove::DEEP_TO * span)
			++deeps;
		deepest = chance(-1, OtherDeep) < groove::OTHER_DEEP ? static_cast<int>(chance(-1, WhichDeep) * deeps) : 0;
		middle = nearest(groove::OPEN_AT + groove::OPEN_WIDTH * (2.0 * chance(-1, Open) - 1.0), 1u << deepest, groove::OPEN_RINGS);
		lights[0] = nearest(1.0, 1u << deepest, 0.0);
		lights[1] = nearest(groove::SECOND_LIGHT, 1u << deepest | 1u << middle | 1u << lights[0], 0.0);
	}

	int StrokeParts::nearest(double way, unsigned but, double rings) const
	{
		const double low = sorted.front().landing, wanted = low + way * (sorted[static_cast<std::size_t>(count - 1)].landing - low);
		double longest = 1.0e-9;
		for (int i = 0; i < count; ++i)
			longest = std::max(longest, sorted[static_cast<std::size_t>(i)].ring);
		int best = -1;
		const auto far = [&](int i) { return std::abs(sorted[static_cast<std::size_t>(i)].landing - wanted) - rings * sorted[static_cast<std::size_t>(i)].ring / longest; };
		for (const unsigned skipped : {but, 0u})
			for (int i = 0; i < count && (best < 0 || skipped == but); ++i)
				if ((skipped >> i & 1u) == 0 && (best < 0 || far(i) < far(best)))
					best = i;
		return best;
	}

	double StrokeParts::ringOf(int wanted) const
	{
		const auto found = std::find_if(sorted.begin(), sorted.begin() + count, [wanted](const StrokeSpot &one) { return one.key == wanted; });
		return found != sorted.begin() + count ? found->ring : 0.0;
	}
}
