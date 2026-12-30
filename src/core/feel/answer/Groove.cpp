// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/feel/answer/Groove.h"
#include <algorithm>
#include <cmath>
#include "core/feel/answer/GrooveConstants.hpp"
#include "core/dice/IntensityLaw.hpp"

namespace instrument
{
	namespace
	{
		enum { Style = 24, HowMany, Turned, Later, Answers, Breathes, WhichAnswer, Pulls };
		constexpr int WHOLE = -2; // asked once for the whole idea
	}

	double Groove::reach(double intensity) { return groove::REACH_FROM + groove::REACH_SPAN * std::clamp(intensity, 0.0, 1.0); }

	double Groove::beside(double rank, bool struck, bool along)
	{
		if (along)
			return struck ? rank * groove::WITH : rank + groove::WITHOUT;
		return struck ? rank + groove::OVER : rank * groove::BETWEEN;
	}

	int Groove::pulses(std::array<int, SEQ_CAPACITY> &found) const
	{
		int count = 0;
		for (int i = 0; i < grid.barSteps(); ++i)
			if (grid.strength(i) <= 2)
				found[static_cast<std::size_t>(count++)] = i;
		return count;
	}

	void Groove::onBeats(Bar &deep, Bar &open) const
	{
		int beat = 0;
		for (int i = 0; i < grid.barSteps(); ++i)
			if (grid.startsGroup(i))
				(beat++ % 2 == 0 ? deep : open)[static_cast<std::size_t>(i)] = true;
	}

	void Groove::spread(Bar &deep, Bar &open) const
	{
		std::array<int, SEQ_CAPACITY> places{};
		const int count = pulses(places);
		const int many = std::clamp(static_cast<int>(std::lround(count * (groove::FEWEST_DEEP + (groove::MOST_DEEP - groove::FEWEST_DEEP) * chance(WHOLE, HowMany)))), 1, count);
		int last = -1;
		const auto answer = [&](int from, int to)
		{
			if (to - from >= 2)
				open[static_cast<std::size_t>(places[static_cast<std::size_t>((from + to + (chance(WHOLE, Turned) < 0.5 ? 1 : 0)) / 2)])] = true;
		};
		for (int i = 0; i < count; ++i)
		{
			if (i * many % count >= many)
				continue;
			deep[static_cast<std::size_t>(places[static_cast<std::size_t>(i)])] = true;
			if (last >= 0)
				answer(last, i);
			last = i;
		}
		if (count - last >= 2)
			open[static_cast<std::size_t>(places[static_cast<std::size_t>((last + count) / 2)])] = true;
	}

	void Groove::base(GrooveSheet &found) const
	{
		Bar deep{}, open{}, more{};
		const bool beats = chance(WHOLE, Style) < groove::ON_BEATS;
		beats ? onBeats(deep, open) : spread(deep, open);
		std::array<int, SEQ_CAPACITY> places{};
		const int count = pulses(places), steps = grid.barSteps();
		for (int k = 0, wanted = count > 3 ? 1 + static_cast<int>(groove::MOST_ANSWERS * chance(WHOLE, Answers)) : 0; k < wanted; ++k)
		{
			const int place = places[static_cast<std::size_t>(chance(k, WhichAnswer) * count)];
			more[static_cast<std::size_t>(chance(k, Pulls) < groove::PULLING ? (place + steps - 1) % steps : place)] = true;
		}
		const bool breathes = grid.barCount() > 1 && chance(WHOLE, Breathes) < groove::BREATH;
		for (int i = 0; i < grid.count(); ++i)
		{
			const int place = i % steps;
			const auto at = static_cast<std::size_t>(place);
			const bool light = breathes && grid.barOf(i) == grid.barCount() - 1 && place >= steps / 2; // the ground goes, and comes back on the first beat
			const double later = chance(place, Later);
			if (deep[at])
				found.add({static_cast<double>(i), light ? parts.open() : parts.deep(), 1.0f, i == 0 ? 0.0 : place == 0 ? 0.5 * groove::DEEP_FROM : groove::DEEP_FROM + groove::DEEP_SPAN * later});
			else if (open[at])
				found.add({static_cast<double>(i), parts.open(), 1.0f, groove::OPEN_FROM + groove::OPEN_SPAN * later});
			else if (more[at])
				found.add({static_cast<double>(i), later < 0.4 ? parts.deep() : parts.open(), 1.0f, groove::ANSWER_FROM + groove::ANSWER_SPAN * later});
		}
	}
}
