// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/feel/answer/StrokeTiming.h"
#include <algorithm>
#include <cmath>
#include "core/feel/answer/TimingConstants.hpp"
#include "core/feel/PocketEar.h"

namespace instrument
{
	double StrokeTiming::place(const StrokeMoment &stroke, const SequencerGrid &grid, const Pocket &pocket, double loose, double rising, double secondsPerQuarter)
	{
		if (stroke.quarter < quarter - 1.0e-6)
			rest(); // the song moved back
		if (quarter >= 0.0)
			time += (stroke.quarter - quarter) * secondsPerQuarter;
		quarter = stroke.quarter;
		const double hand = hands.strike(time, stroke.force, stroke.head, stroke.landing) * pocket.loose - timing::PUSH * std::clamp(rising, -1.0, 1.0);
		const double bars = stroke.fromStart / grid.barQuarters();
		const bool first = std::abs(bars - std::round(bars)) < 1.0e-6;
		const double heard = std::min(1.0, 2.0 * loose);
		const double seconds = heard * (pocket.lag + PocketEar::swing(pocket, grid, stroke.fromStart) * secondsPerQuarter) + 2.0 * loose * (first ? timing::ON_THE_BAR : 1.0) * hand;
		auto &before = last[static_cast<std::size_t>(stroke.head)];
		if (before.quarter == stroke.quarter)
			return before.at - stroke.quarter;
		const double wanted = stroke.quarter + std::max(first ? 0.0 : -timing::MOST_EARLY, seconds) / secondsPerQuarter; // everybody meets on the bar: nobody is there before it
		before = {stroke.quarter, before.at < 0.0 || loose <= 0.0 ? wanted : std::max(wanted, before.at + timing::APART / secondsPerQuarter)};
		return before.at - stroke.quarter;
	}
}
