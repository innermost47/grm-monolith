// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/feel/answer/FeelExchange.h"
#include <algorithm>
#include <cmath>
#include "core/feel/FigureEar.h"
#include "core/feel/PocketEar.h"
#include "core/feel/answer/ExchangeConstants.hpp"

namespace instrument
{
	namespace
	{
		constexpr int CELLS = RhythmFigure::PER_QUARTER;

		// The first cell of a stretch of `length`, at or before this one.
		long long startOf(long long cell, long long length) { return cell - (cell % length + length) % length; }

		// How far the answer may be from its question: whole bars, or half of them where a half is a strong place too.
		long long turnOf(long long bar) { return bar >= 4 * CELLS && bar % (2 * CELLS) == 0 ? bar / 2 : bar; }
	}

	bool FeelExchange::listen(const FeelFigure &heard, const SequencerGrid &grid, double origin, double at, double secondsPerQuarter)
	{
		chosen = Exchange::NOBODY;
		best = 0.0;
		now.count = 0;
		const auto bar = std::llround(grid.barQuarters() * CELLS), before = std::llround((at - origin) * CELLS) - FigureEar::LINE; // the cell before the line
		if (bar <= 0)
			return false;
		FigureEar::Line line;
		auto pocket = PocketEar::listen(heard, grid, origin, at, secondsPerQuarter, 0.0);
		FigureEar::lay(heard, grid, origin, at, secondsPerQuarter, pocket, line);
		const auto force = [&line](int i) { return line[static_cast<std::size_t>(i)]; };
		if (pocket.eighths != 0.0 || pocket.sixteenths != 0.0) // three for two sound like a swing, but a swing has nothing at the first third of a beat
		{
			FigureEar::Line straight;
			pocket.eighths = pocket.sixteenths = 0.0;
			FigureEar::lay(heard, grid, origin, at, secondsPerQuarter, pocket, straight);
			for (int i = std::max(0, FigureEar::LINE - static_cast<int>(2 * bar)); i < FigureEar::LINE; ++i)
				if (straight[static_cast<std::size_t>(i)] > 0.0f && ((before + i) % CELLS + CELLS) % CELLS == CELLS / 3)
				{
					line = straight;
					break;
				}
		}
		int last = FigureEar::LINE - 1;
		while (last >= 0 && force(last) <= 0.0f)
			--last;
		if (last < 0)
			return false;
		const auto least = std::llround(exchange::LEAST_BARS * static_cast<double>(bar));
		const auto oldest = static_cast<int>(std::max<long long>(0, startOf(before + last - least, bar) - before));
		int first = oldest;
		for (int i = last, next = last, strokes = 1; i >= std::max<long long>(0, last - bar - least); --i) // his last breath, unless what follows is too short
		{
			if (force(i) <= 0.0f || i == last)
				continue;
			if (next - i >= exchange::BREATH * CELLS && last - next >= least && strokes >= exchange::SHORT)
			{
				first = next;
				break;
			}
			next = i;
			++strokes;
		}
		while (force(first) <= 0.0f)
			++first;
		const double soon = (at - origin + exchange::READY / secondsPerQuarter) * CELLS;
		const auto turn = turnOf(bar);
		const auto moved = turn * static_cast<long long>(std::ceil((soon - static_cast<double>(before + first)) / static_cast<double>(turn)));
		landed = (before + last) % bar == 0;
		for (int i = first; i <= last; ++i)
			if (force(i) > 0.0f)
			{
				const auto cell = before + i + moved;
				const double step = static_cast<double>((cell % bar + bar) % bar) / CELLS / grid.quarters();
				now.add({origin + static_cast<double>(cell) / CELLS, force(i), std::abs(step - std::round(step)) < 1.0e-6 && grid.strength(static_cast<int>(std::lround(step))) < 2});
			}
		const auto end = before + last + moved, length = static_cast<long long>(last - first);
		now.end = origin + static_cast<double>(end) / CELLS;
		now.until = origin + static_cast<double>(startOf(end + length + bar - 1, bar)) / CELLS;
		return now.count >= exchange::LEAST;
	}

	double FeelExchange::odds(const Call &call) const
	{
		return std::clamp(call.energy - exchange::WARM, exchange::COOLEST, exchange::WARMEST) + exchange::CLEAR * call.pulse.clear - exchange::FLOATING * call.pulse.floating +
			   (landed ? exchange::LANDED : exchange::HANGS) + trust - (call.track == last ? exchange::HIS_TURN : 0.0) + 2.0 * exchange::EAGER * (call.open - exchange::SHARE);
	}

	void FeelExchange::weigh(const Call &call)
	{
		if (now.count < exchange::LEAST || call.open <= 0.0 || call.pulse.floating > exchange::ADRIFT)
			return;
		const double its = odds(call);
		if (its <= 0.0 && call.open < 1.0)
			return;
		if (chosen == Exchange::NOBODY || its > best)
		{
			best = its;
			chosen = call.track;
		}
	}

	bool FeelExchange::answers(int source)
	{
		trust *= exchange::FORGETS;
		now.track = chosen;
		if (chosen == Exchange::NOBODY)
			return false;
		last = chosen;
		now.source = source;
		++now.stamp;
		return true;
	}

	void FeelExchange::returned()
	{
		trust = exchange::ACCEPTED;
		drop();
	}

	void FeelExchange::ignored()
	{
		trust = exchange::IGNORED;
		drop();
	}
}
