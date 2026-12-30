// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/feel/LiveEntryTest.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
#include "core/feel/answer/LiveConstants.hpp"
#include "core/feel/answer/LiveEntry.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		constexpr int IDEAS = 200, DEEP = 36;
		constexpr double START = 32.0, STEP = 0.125; // quarters, seconds
		constexpr std::array<StrokeSpot, 4> DRUM{{{DEEP, 0.0, 0.9}, {38, 0.5, 0.5}, {40, 0.8, 0.15}, {42, 1.0, 0.08}}};
		using Figure = std::vector<std::pair<int, float>>; // step, strength

		bool check(bool ok, const char *what)
		{
			std::printf("    [%s] %s\n", ok ? "ok" : "FAIL", what);
			return ok;
		}

		// The figure was played in the bar before START; now: steps after it.
		std::unique_ptr<LivePlan> entry(const SequencerGrid &grid, const Figure &played, double now, double energy, int seed)
		{
			FeelFigure heard;
			for (const auto &[step, strength] : played)
				heard.add(START - grid.barQuarters() + step * grid.quarters(), strength);
			auto plan = std::make_unique<LivePlan>();
			LiveEntry(grid, STEP, SeededChance{0x9E3779B97F4A7C15ull * static_cast<std::uint64_t>(seed + 1)}).plan(heard, START, START + now * grid.quarters(), energy, DRUM.data(), static_cast<int>(DRUM.size()), *plan);
			return plan;
		}
		bool holds(const LivePlan &plan, int step)
		{
			return std::any_of(plan.begin(), plan.end(), [step](const LiveStroke &one) { return std::abs(one.at - step) < 0.01; });
		}

		bool takesTheFigure()
		{
			const SequencerGrid grid{SequencerGrid::common, false};
			const Figure played{{0, 0.9f}, {3, 0.85f}, {6, 0.9f}, {8, 0.4f}, {10, 0.8f}, {13, 0.45f}};
			bool accents = true, theirs = true, more = true, again = true;
			int others = 0;
			std::array<int, 3> strokes{};
			for (int seed = 0; seed < IDEAS; ++seed)
			{
				const auto calm = entry(grid, played, 0.0, 0.0, seed), half = entry(grid, played, 0.0, 0.5, seed), full = entry(grid, played, 0.0, 1.0, seed);
				for (const auto *plan : {calm.get(), half.get(), full.get()})
					for (const int accent : {3, 6, 10})
						accents &= holds(*plan, accent);
				for (int i = 0; i + 1 < calm->count; ++i)
					theirs &= std::any_of(played.begin(), played.end(), [&](const auto &one) { return std::abs((*calm)[i].at - one.first) < 0.01; });
				more &= calm->count <= half->count && half->count <= full->count;
				const auto same = entry(grid, played, 0.0, 1.0, seed), other = entry(grid, played, 0.0, 1.0, seed + 1);
				const auto alike = [&](const LivePlan &a, const LivePlan &b)
				{ return std::equal(a.begin(), a.end(), b.begin(), b.end(), [](const LiveStroke &x, const LiveStroke &y) { return x.at == y.at && x.key == y.key && x.velocity == y.velocity; }); };
				again &= alike(*full, *same);
				others += alike(*full, *other) ? 0 : 1;
				strokes[0] += calm->count;
				strokes[1] += half->count;
				strokes[2] += full->count;
			}
			std::printf("    6 strokes heard: %.1f in a calm entry, %.1f halfway, %.1f at the fullest\n", 1.0 * strokes[0] / IDEAS, 1.0 * strokes[1] / IDEAS, 1.0 * strokes[2] / IDEAS);
			bool ok = check(accents, "the accents that were heard always come back, at their place");
			ok &= check(theirs, "a calm entry plays nothing else than what was heard");
			ok &= check(more && strokes[2] > strokes[0] + 3 * IDEAS, "the energy tightens it");
			return ok & check(again && others > IDEAS / 2, "the same place in the song gives the same entry, another place another one");
		}

		bool growsToTheBeat()
		{
			const SequencerGrid grid{SequencerGrid::common, false};
			Figure even;
			for (int i = 0; i < 16; i += 2)
				even.push_back({i, 0.8f});
			double early = 0.0, late = 0.0;
			int first = 0, last = 0;
			bool lands = true;
			for (int seed = 0; seed < IDEAS; ++seed)
			{
				const auto plan = entry(grid, even, 0.0, 0.6, seed);
				for (int i = 0; i + 1 < plan->count; ++i)
				{
					const auto &one = (*plan)[i];
					if (one.at < 6.0)
						early += one.velocity, ++first;
					else if (one.at >= 11.0)
						late += one.velocity, ++last;
					lands &= one.velocity <= (*plan)[plan->count - 1].velocity;
				}
				const auto &beat = (*plan)[plan->count - 1];
				lands &= beat.at == 16.0 && beat.key == DEEP;
			}
			std::printf("    strength %.2f at first, %.2f before the first beat\n", early / first, late / last);
			bool ok = check(late / last > 1.2 * early / first, "it grows towards the first beat");
			return ok & check(lands, "and lands on it with the deep stroke, the strongest");
		}

		bool whateverWasHeard()
		{
			const SequencerGrid grid{SequencerGrid::common, false};
			bool ok = check(entry(grid, {}, 0.0, 1.0, 1)->count == 0, "nothing was heard: no entry");
			int least = 1000;
			for (int seed = 0; seed < IDEAS; ++seed)
				least = std::min(least, entry(grid, {{0, 0.5f}}, 0.0, 0.2, seed)->count - 1);
			std::printf("    after one long note, %d strokes at least\n", least);
			ok &= check(least >= 1, "long notes: a pulse of his own");
			const auto tight = entry(grid, {{0, 0.9f}, {4, 0.9f}, {8, 0.9f}, {12, 0.9f}}, 15.9, 1.0, 1);
			return ok & check(tight->count == 1 && (*tight)[0].at == 16.0, "launched on the edge of the bar: the first beat only");
		}

		bool everyMeter()
		{
			bool inside = true, order = true, beat = true;
			int meters = 0;
			for (int meter = 100; meter < 1700; ++meter)
				for (const bool triplets : {false, true})
				{
					const SequencerGrid grid{meter, triplets, 1};
					if (!SequencerGrid::valid(meter) || grid.barSteps() > SEQ_BAR_CAPACITY)
						continue;
					++meters;
					Figure all;
					for (int i = 0; i < grid.barSteps(); ++i)
						all.push_back({i, i % 3 == 0 ? 0.9f : 0.5f});
					const double now = 0.3 * grid.barSteps();
					const auto plan = entry(grid, all, now, 1.0, meter);
					double before = now;
					for (const auto &one : *plan)
					{
						inside &= one.at > now && one.at <= grid.barSteps() && one.until > one.at;
						order &= one.at >= before;
						before = one.at;
					}
					beat &= before == grid.barSteps();
				}
			std::printf("    %d meters\n", meters);
			return check(meters > 20 && inside && order && beat, "in every meter, from the launch to the first beat, in order");
		}
	}

	bool LiveEntryTest::run()
	{
		bool ok = takesTheFigure();
		ok &= growsToTheBeat();
		ok &= whateverWasHeard();
		return ok & everyMeter();
	}
}
