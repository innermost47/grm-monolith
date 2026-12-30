// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/feel/answer/StrokeParts.h"
#include <algorithm>
#include <cmath>
#include "core/feel/answer/GrooveConstants.hpp"

namespace instrument
{
	StrokeParts::StrokeParts(const StrokeSpot *spots, int howMany, const SeededChance &chance) : count(std::min(howMany, MOST))
	{
		if (count <= 0)
			return;
		std::copy(spots, spots + count, sorted.begin());
		std::sort(sorted.begin(), sorted.begin() + count, [](const StrokeSpot &a, const StrokeSpot &b) { return a.landing != b.landing ? a.landing < b.landing : a.key < b.key; });
		enum { OtherDeep, WhichDeep, Open, OtherLight, OtherHand };
		const double low = sorted.front().landing, span = sorted[static_cast<std::size_t>(count - 1)].landing - low;
		int deeps = 1;
		while (deeps < count && sorted[static_cast<std::size_t>(deeps)].landing <= low + groove::DEEP_TO * span)
			++deeps;
		deepest = chance(-1, OtherDeep) < groove::OTHER_DEEP ? static_cast<int>(chance(-1, WhichDeep) * deeps) : 0;
		middle = nearest(groove::OPEN_AT + groove::OPEN_WIDTH * (2.0 * chance(-1, Open) - 1.0), std::uint64_t{1} << deepest, groove::OPEN_RINGS);
		lights[0] = nearest(1.0, std::uint64_t{1} << deepest, 0.0);
		lights[1] = nearest(groove::SECOND_FROM + groove::SECOND_SPAN * chance(-1, OtherLight), std::uint64_t{1} << deepest | std::uint64_t{1} << middle | std::uint64_t{1} << lights[0], 0.0);
		if (const int dry = across(lights[0]); dry >= 0 && chance(-1, OtherHand) < groove::OTHER_HAND)
			lights[1] = dry;
	}

	double StrokeParts::longest() const
	{
		double most = 1.0e-9;
		for (int i = 0; i < count; ++i)
			most = std::max(most, sorted[static_cast<std::size_t>(i)].ring);
		return most;
	}

	int StrokeParts::across(int from) const
	{
		const double far = groove::ACROSS * (sorted[static_cast<std::size_t>(count - 1)].landing - sorted.front().landing), dry = groove::DRY * longest();
		int best = -1;
		for (int i = 0; i < count; ++i)
			if (const auto &one = sorted[static_cast<std::size_t>(i)]; one.ring > 0.0 && one.ring <= dry && std::abs(one.landing - sorted[static_cast<std::size_t>(from)].landing) > far &&
				(best < 0 || one.ring < sorted[static_cast<std::size_t>(best)].ring))
				best = i;
		return best;
	}

	int StrokeParts::nearest(double way, std::uint64_t but, double rings) const
	{
		const double low = sorted.front().landing, wanted = low + way * (sorted[static_cast<std::size_t>(count - 1)].landing - low);
		const double ringing = longest();
		int best = -1;
		const auto far = [&](int i) { return std::abs(sorted[static_cast<std::size_t>(i)].landing - wanted) - rings * sorted[static_cast<std::size_t>(i)].ring / ringing; };
		for (const std::uint64_t skipped : {but, std::uint64_t{0}})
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
