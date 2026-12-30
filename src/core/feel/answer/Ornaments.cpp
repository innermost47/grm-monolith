// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/feel/answer/Ornaments.h"
#include <algorithm>
#include <cmath>
#include "core/feel/answer/TimingConstants.hpp"
#include "core/feel/answer/GrooveConstants.hpp"
#include "core/feel/FigureLaw.h"

namespace instrument
{
	namespace
	{
		enum { Rank = 8, Which = 10, Three = 12, Short = 14, ThreeRank = 16 }; // what is asked of chance; two of each (Ornaments::salt)
	}

	GrooveStroke Ornaments::stroke(double at, double rank, int strength, double leans) const
	{
		const int step = static_cast<int>(at), place = step % grid.barSteps();
		const bool other = chance(place, Which + salt(step)) > groove::LIGHTEST;
		const double force = timing::GHOST[strength] + leans - (other ? timing::OTHER : 0.0); // the ear hears the base through them
		return {at, strength == 2 && other ? parts.open() : parts.light(other), static_cast<float>(std::max(timing::FAINTEST, force)), rank};
	}

	void Ornaments::join(GrooveStroke &one) const
	{
		if (lean == nullptr)
			return;
		const double share = lean->share(one.key / MIDI_KEY_COUNT), pull = FigureLaw::pull(lean->at(one.at));
		one.rank += share * FigureLaw::rank(pull);
		one.velocity = static_cast<float>(FigureLaw::firm(one.velocity, pull, share));
	}

	int Ornaments::threes(int start) const
	{
		if (lean == nullptr || grid.division() != 4 || lean->share(parts.light(false) / MIDI_KEY_COUNT) <= 0.0)
			return 0;
		const float three = lean->at(start + 4.0 / 3.0) + lean->at(start + 8.0 / 3.0), four = lean->at(start + 1) + lean->at(start + 2) + lean->at(start + 3);
		return three > four ? 1 : four > 0.0f ? -1 : 0;
	}

	double Ornaments::covering(const Places &places, int step) const
	{
		for (int back = 1; back <= step; ++back)
			if (const auto *before = places[static_cast<std::size_t>(step - back)].stroke)
			{
				const double ring = parts.ringOf(before->key);
				return ring > 0.0 ? std::max(0.0, 1.0 - back * seconds / ring) : 0.0;
			}
		return 0.0;
	}

	void Ornaments::ternary(Places &places, GrooveSheet &found) const
	{
		const int beat = grid.division();
		if (beat != 4 && beat != 3)
			return;
		const auto empty = [&](int from, int to)
		{
			for (int i = from; i < to; ++i)
				if (places[static_cast<std::size_t>(i)].stroke != nullptr)
					return false;
			return true;
		};
		for (int start = 0; start + beat <= grid.count(); start += beat)
		{
			const int place = start % grid.barSteps(), own = salt(start);
			const bool closing = start + beat == grid.count();
			const int his = threes(start);
			if (his < 0 || (his == 0 && chance(place, Three + own) >= (closing ? groove::TERNARY_CLOSING : groove::TERNARY_CHANCE)))
				continue;
			const bool half = his == 0 && beat == 4 && chance(place, Short + own) < groove::TERNARY_SHORT;
			const int from = half ? start + beat / 2 : start, more = beat == 3 ? 2 : 3; // two for three, on a grid of threes
			if (!empty(from + 1, start + beat))
				continue;
			const double apart = static_cast<double>(start + beat - from) / more;
			if (seconds > 0.0 && apart * seconds < 0.5 * groove::HAND_SECONDS)
				continue;
			const double rank = groove::TERNARY_FROM + groove::TERNARY_SPAN * chance(place, ThreeRank + own) + groove::COVERED * groove::RINGING * covering(places, from + 1);
			for (int i = places[static_cast<std::size_t>(from)].stroke != nullptr ? 1 : 0; i < more; ++i)
			{
				auto one = stroke(from + i * apart, his > 0 ? mirror::THREE_FOR_TWO + mirror::SOONER : rank, i == 0 ? 2 : 3);
				join(one);
				found.add(one);
			}
			for (int i = from; i < start + beat; ++i)
				places[static_cast<std::size_t>(i)].ternary = true;
		}
	}

	void Ornaments::between(const Places &places, GrooveSheet &found) const
	{
		for (int i = 0; i < grid.count(); ++i)
		{
			const auto &here = places[static_cast<std::size_t>(i)];
			if (here.stroke != nullptr || here.ternary)
				continue;
			const int strength = grid.strength(i), place = i % grid.barSteps();
			const auto *next = places[static_cast<std::size_t>((i + 1) % grid.count())].stroke;
			double rank = groove::ORNAMENT[strength] + groove::ORNAMENT_SPREAD * (chance(place, Rank + salt(i)) - 0.5) + groove::RINGING * covering(places, i);
			const bool towards = next != nullptr && next->key == parts.deep(), after = i > 0 && places[static_cast<std::size_t>(i - 1)].stroke != nullptr;
			if (towards)
				rank -= groove::PICKUP;
			auto one = stroke(i, rank, strength, (towards ? timing::TOWARDS : 0.0) - (after ? timing::REBOUND : 0.0));
			join(one);
			found.add(one);
		}
	}

	// Two hands take turns: neither lands twice within the time it needs. The last to come gives way, never to one that comes later.
	void Ornaments::spare(GrooveSheet &found, int from) const
	{
		if (seconds <= 0.0)
			return;
		std::sort(found.begin() + from, found.end(), [](const GrooveStroke &a, const GrooveStroke &b) { return a.rank != b.rank ? a.rank < b.rank : a.at < b.at; });
		int kept = from;
		for (int i = from; i < found.count; ++i)
			if (const auto one = found.strokes[static_cast<std::size_t>(i)]; hasTime(found, kept, one.at))
				found.strokes[static_cast<std::size_t>(kept++)] = one;
		found.count = kept;
	}

	bool Ornaments::hasTime(const GrooveSheet &found, int count, double at) const
	{
		const double far = grid.count() + groove::HAND_SECONDS / seconds;
		std::array<double, 2> before{far, far}, after{far, far}; // the two nearest, how far
		for (int i = 0; i < count; ++i)
		{
			const double away = found.strokes[static_cast<std::size_t>(i)].at - at;
			auto &side = away < 0.0 ? before : after;
			const double apart = std::abs(away);
			side = apart < side[0] ? std::array<double, 2>{apart, side[0]} : std::array<double, 2>{side[0], std::min(side[1], apart)};
		}
		const double hand = groove::HAND_SECONDS / seconds - 1.0e-6;
		return std::min(before[0], after[0]) >= 0.5 * hand && std::min({before[1], after[1], before[0] + after[0]}) >= hand;
	}

	void Ornaments::around(const GrooveSheet &base, GrooveSheet &found, bool threes) const
	{
		Places places{};
		for (const auto &one : base)
			if (const int step = static_cast<int>(std::lround(one.at)); step >= 0 && step < grid.count())
				places[static_cast<std::size_t>(step)].stroke = &one;
		if (threes)
			ternary(places, found);
		const int from = found.count;
		between(places, found);
		spare(found, from);
	}
}
