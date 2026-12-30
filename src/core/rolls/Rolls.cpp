// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/rolls/Rolls.h"
#include <algorithm>
#include <cmath>
#include "core/rolls/RollConstants.hpp"

namespace instrument
{
	namespace
	{
		enum { There = 48, When = 50 }; // what is asked of chance
	}

	int Rolls::cuts(double span) const
	{
		for (const int many : roll::CUTS)
		{
			const double each = span * seconds / many;
			if (seconds <= 0.0 ? many == 4 : each >= (many > 4 ? roll::UNHURRIED : roll::FASTEST))
				return many;
		}
		return 0;
	}

	bool Rolls::isStruck(const GrooveSheet &base, double at)
	{
		return std::any_of(base.begin(), base.end(), [at](const GrooveStroke &one) { return std::abs(one.at - at) < roll::SAME_PLACE; });
	}

	bool Rolls::isFree(const GrooveSheet &base, double from, double to)
	{
		return std::none_of(base.begin(), base.end(), [=](const GrooveStroke &one) { return one.at > from + roll::SAME_PLACE && one.at < to - roll::SAME_PLACE; });
	}

	void Rolls::add(double from, double target, double span, double rank, int id, bool longer, const GrooveSheet &base, GrooveSheet &found) const
	{
		const int many = cuts(span), all = longer ? 2 * many : many;
		const double each = span / many;
		bool first = true;
		for (int k = 0; k < all; ++k)
		{
			const double at = target - (all - k) * each;
			if (at < from - 1.0e-9 || isStruck(base, at))
				continue; // the hand that struck there goes on from it
			const bool half = longer && k == many;
			const double way = all > 1 ? static_cast<double>(k) / (all - 1) : 1.0;
			const double force = (roll::FROM + (roll::TO - roll::FROM) * std::pow(way, roll::GROWS)) * (k % many == 0 ? roll::LEANS : 1.0);
			const int key = parts.light(k % 4 == 2);
			found.add({at, key, static_cast<float>(force), rank + (longer && k < many ? roll::LONGER : 0.0), id, first || half});
			first = false;
		}
	}

	void Rolls::towards(const GrooveSheet &base, GrooveSheet &found) const
	{
		const double span = roll::SHORT / grid.quarters();
		if (cuts(span) == 0)
			return;
		const double ringing = roll::RINGING * std::min(1.0, parts.ringOf(parts.light(false)));
		int id = 0;
		double before = -1.0e9;
		for (int step = 1; step <= grid.count(); ++step)
		{
			const bool loop = step == grid.count(), bar = !loop && step % grid.barSteps() == 0;
			const double target = step;
			if (!loop && grid.strength(step) > 1)
				continue; // it falls on what carries the bar
			if (!isStruck(base, loop ? 0.0 : target) || !isFree(base, target - span, target) || target - span < 0.0)
				continue;
			if (!loop && chance(step, There) >= (bar ? roll::BAR_CHANCE : roll::BEAT_CHANCE))
				continue;
			const bool longer = target - 2.0 * span >= before - 1.0e-9 && target - 2.0 * span >= 0.0 && isFree(base, target - 2.0 * span, target);
			const double rank = (loop ? roll::LOOP_END : bar ? roll::BAR_END : roll::BEAT_END) + roll::SPREAD * (chance(step, When) - 0.5) + ringing;
			add(target - (longer ? 2.0 : 1.0) * span, target, span, rank, ++id, longer, base, found);
			before = target;
		}
	}
}
