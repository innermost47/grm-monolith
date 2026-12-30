// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/modules/PlayerHands.h"
#include <algorithm>
#include <cmath>
#include <numeric>
#include "core/modules/PlayerConstants.hpp"

namespace instrument
{
	PlayerHands::PlayerHands(const std::vector<PlayerHead> &heads)
	{
		std::vector<int> order(heads.size()); // the widest first
		std::iota(order.begin(), order.end(), 0);
		std::stable_sort(order.begin(), order.end(), [&](int a, int b) { return heads[static_cast<std::size_t>(a)].width > heads[static_cast<std::size_t>(b)].width; });
		const auto of = [&](std::size_t rank) -> const PlayerHead & { return heads[static_cast<std::size_t>(order[rank])]; };
		const auto partner = [&](const std::string &bol, std::size_t from) -> std::pair<std::size_t, std::size_t>
		{
			for (std::size_t rank = from; rank < order.size(); ++rank)
				if (const auto &bols = of(rank).bols; !bol.empty())
					if (const auto found = std::find(bols.begin(), bols.end(), bol); found != bols.end())
						return {rank, static_cast<std::size_t>(found - bols.begin())};
			return {order.size(), 0};
		};

		std::vector<Stroke> both;
		std::vector<std::string> met;
		for (std::size_t rank = 0; rank < order.size(); ++rank)
			for (std::size_t i = 0; i < of(rank).spots.size(); ++i)
			{
				const auto &bol = of(rank).bols[i];
				if (const auto [other, at] = partner(bol, rank + 1); other < order.size() && std::find(met.begin(), met.end(), bol) == met.end())
				{
					met.push_back(bol);
					both.push_back({{{order[rank], of(rank).spots[i].key}, {order[other], of(other).spots[at].key}}, 0.0, std::min(of(rank).spots[i].ring, of(other).spots[at].ring)});
				}
			}
		const auto edge = [](const PlayerHead &head, bool deep)
		{
			const auto by = [](const StrokeSpot &a, const StrokeSpot &b) { return a.landing < b.landing; };
			return (deep ? std::min_element(head.spots.begin(), head.spots.end(), by) : std::max_element(head.spots.begin(), head.spots.end(), by))->key;
		};
		if (both.empty() && order.size() > 1 && !of(0).spots.empty() && !of(order.size() - 1).spots.empty())
			both.push_back({{{order.front(), edge(of(0), true)}, {order.back(), edge(of(order.size() - 1), false)}}, 0.0});
		for (std::size_t i = 0; i < both.size(); ++i)
			both[i].landing = player::BOTH_TO * static_cast<double>(i) / static_cast<double>(both.size());
		strokes = std::move(both);
		for (std::size_t rank = 0; rank < order.size(); ++rank)
			for (std::size_t i = 0; i < of(rank).spots.size(); ++i)
				if (std::find(met.begin(), met.end(), of(rank).bols[i]) == met.end())
					strokes.push_back({{{order[rank], of(rank).spots[i].key}},
						player::ONE_FROM + (1.0 - player::ONE_FROM) * (static_cast<double>(rank) + of(rank).spots[i].landing) / static_cast<double>(order.size()), of(rank).spots[i].ring});
	}

	std::vector<StrokeSpot> PlayerHands::spots() const
	{
		std::vector<StrokeSpot> all;
		for (std::size_t i = 0; i < strokes.size(); ++i)
			all.push_back({static_cast<int>(i), strokes[i].landing, strokes[i].ring});
		return all;
	}

	std::vector<DrawnStep> PlayerHands::partOf(int head, const std::vector<DrawnStep> &drawn, const std::vector<int> &taken) const
	{
		std::vector<DrawnStep> part(drawn.size());
		int last = -1; // a silent step keeps the stroke before it
		for (const auto &stroke : strokes)
			for (const auto &hit : stroke.hits)
				if (last < 0 && hit.head == head)
					last = hit.key;
		for (std::size_t i = 0; i < drawn.size(); ++i)
		{
			const auto &stroke = strokes[static_cast<std::size_t>(std::clamp(drawn[i].note, 0, static_cast<int>(strokes.size()) - 1))];
			const int left = player::HANDS - (i < taken.size() ? taken[i] : 0);
			const auto reached = stroke.hits.begin() + std::clamp(left, 0, static_cast<int>(stroke.hits.size()));
			const auto mine = std::find_if(stroke.hits.begin(), reached, [head](const Hit &hit) { return hit.head == head; });
			part[i].velocity = drawn[i].velocity;
			if ((part[i].gate = drawn[i].gate && mine != reached))
				last = mine->key;
			part[i].note = last;
		}
		return part;
	}

	std::vector<GrooveStroke> PlayerHands::partOf(int head, const std::vector<GrooveStroke> &drawn) const
	{
		std::vector<GrooveStroke> part;
		for (auto one : drawn)
			for (const auto &hit : strokes[static_cast<std::size_t>(std::clamp(one.key, 0, static_cast<int>(strokes.size()) - 1))].hits)
				if (hit.head == head)
				{
					one.key = hit.key;
					part.push_back(one);
					break;
				}
		return part;
	}

	std::vector<GrooveStroke> PlayerHands::onto(const SequencerGrid &grid, const std::vector<GrooveStroke> &some, const SequencerGrid &from)
	{
		std::vector<GrooveStroke> moved;
		for (auto one : some)
			if ((one.at *= from.quarters() / grid.quarters()) < grid.count())
				moved.push_back(one);
		return moved;
	}

	std::vector<DrawnStep> PlayerHands::onto(const SequencerGrid &grid, const std::vector<DrawnStep> &steps, const SequencerGrid &from)
	{
		if (steps.empty())
			return {};
		std::vector<DrawnStep> moved(static_cast<std::size_t>(grid.count()));
		for (std::size_t i = 0; i < moved.size(); ++i) // the silent ones first: no stroke is lost under them
		{
			moved[i] = steps[static_cast<std::size_t>(std::clamp(static_cast<int>(std::lround(static_cast<double>(i) * grid.quarters() / from.quarters())), 0, static_cast<int>(steps.size()) - 1))];
			moved[i].gate = false;
		}
		for (std::size_t i = 0; i < steps.size(); ++i)
			if (const auto at = static_cast<std::size_t>(std::lround(static_cast<double>(i) * from.quarters() / grid.quarters())); steps[i].gate && at < moved.size() && !moved[at].gate)
				moved[at] = steps[i];
		return moved;
	}

	std::string PlayerHands::bolOf(const std::string &stroke)
	{
		const auto from = stroke.find('('), to = stroke.find(')');
		return from != std::string::npos && to != std::string::npos && to > from ? stroke.substr(from + 1, to - from - 1) : std::string();
	}
}
