// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/feel/PocketEar.h"
#include <algorithm>
#include <cmath>
#include "core/feel/answer/TimingConstants.hpp"

namespace instrument
{
	namespace
	{
		// How far from their place some strokes land.
		struct Places
		{
			double weight = 0.0, sum = 0.0, squares = 0.0;
			void add(double away, double heavy)
			{
				weight += heavy;
				sum += heavy * away;
				squares += heavy * away * away;
			}
			double mean() const { return weight > 0.0 ? sum / weight : 0.0; }
			double spread() const { return weight > 0.0 ? std::sqrt(std::max(0.0, squares / weight - mean() * mean())) : 0.0; }
			double sure() const { return weight / (weight + timing::DOUBT); }
		};

		bool swings(const SequencerGrid &grid) { return grid.denominator() == 4 && !grid.triplets; }
		double steady(double spread) { return std::clamp(1.0 - spread / timing::UNSTEADY, 0.0, 1.0); }
		double over(double amount, double least) { return amount > least ? (amount - least) / (1.0 - least / timing::SHUFFLE) : 0.0; }
	}

	Pocket PocketEar::listen(const FeelFigure &heard, const SequencerGrid &grid, double barOrigin, double now, double secondsPerQuarter, double doubt)
	{
		double last = -1.0;
		heard.between(0.0, now, [&](const FigureStroke &one) { last = std::max(last, one.quarter); });
		if (last < 0.0)
			return {};
		const auto each = [&](const auto &use)
		{
			heard.between(std::max(0.0, last - timing::SPAN), now, [&](const FigureStroke &one) { use(one.quarter - barOrigin, std::exp2((one.quarter - last) / timing::HABIT)); });
		};
		Pocket found;
		Places on, half, quarter;
		if (!swings(grid))
		{
			const double step = grid.quarters();
			each([&](double at, double weight)
			{
				const double away = at / step - std::round(at / step);
				if (std::abs(away) < 0.35)
					on.add(away * step, weight);
			});
		}
		else
		{
			const auto inBeat = [](double at) { return at - std::floor(at); };
			each([&](double at, double weight)
			{
				const double place = inBeat(at), away = place > 0.5 ? place - 1.0 : place;
				if (std::abs(away) < timing::NEAR)
					on.add(away, weight);
				else if (place > 0.5 - timing::NEAR && place < 0.5 + timing::LATE_HALF)
					half.add(place - 0.5, weight);
			});
			const double late = std::clamp(half.mean() - on.mean(), 0.0, timing::SHUFFLE);
			found.eighths = over(late, timing::LEAST_SWING) * half.sure() * steady(half.spread());
			const double middle = 0.5 + half.mean() * half.sure();
			each([&](double at, double weight)
			{
				const double place = inBeat(at);
				for (const double usual : {0.5 * middle, 0.5 * (1.0 + middle)})
					if (const double away = place - usual; away > -timing::NEAR && away < timing::LATE_QUARTER)
						quarter.add(away, weight);
			});
			const double inside = std::clamp(quarter.mean() - on.mean(), 0.0, 0.5 * timing::SHUFFLE);
			found.sixteenths = 0.5 * over(2.0 * inside, timing::LEAST_SWING) * quarter.sure() * steady(2.0 * quarter.spread());
		}
		const double lag = on.mean() * secondsPerQuarter, sure = on.sure();
		found.lag = std::clamp(std::copysign(std::max(0.0, std::abs(lag) - doubt), lag), -timing::MOST_LAG, timing::MOST_LAG) * sure;
		found.loose = 1.0 + sure * (std::clamp(on.spread() * secondsPerQuarter / timing::USUAL_SPREAD, timing::TIGHTEST, timing::LOOSEST) - 1.0);
		return found;
	}

	double PocketEar::swing(const Pocket &pocket, const SequencerGrid &grid, double fromBar)
	{
		// What stands on the eighths and the sixteenths, and what runs between them. Three for two swing already.
		if (!swings(grid) || std::abs(8.0 * fromBar - std::round(8.0 * fromBar)) > 1.0e-6)
			return 0.0;
		const double place = fromBar - std::floor(fromBar + 1.0e-9), middle = 0.5 + pocket.eighths;
		const bool second = place > 0.5 - 1.0e-9;
		const double from = second ? middle : 0.0, to = second ? 1.0 : middle, way = 2.0 * (second ? place - 0.5 : place);
		const double turn = 0.5 * (from + to) + pocket.sixteenths;
		return (way < 0.5 ? from + 2.0 * way * (turn - from) : turn + (2.0 * way - 1.0) * (to - turn)) - place;
	}

	double PocketEar::straight(const Pocket &pocket, const SequencerGrid &grid, double fromBar)
	{
		if (!swings(grid))
			return fromBar;
		const double beat = std::floor(fromBar), place = fromBar - beat, middle = 0.5 + pocket.eighths;
		const bool second = place >= middle;
		const double from = second ? middle : 0.0, to = second ? 1.0 : middle, turn = 0.5 * (from + to) + pocket.sixteenths;
		const double way = place < turn ? 0.25 * (place - from) / (turn - from) : 0.25 + 0.25 * (place - turn) / (to - turn);
		return beat + (second ? 0.5 : 0.0) + way;
	}
}
