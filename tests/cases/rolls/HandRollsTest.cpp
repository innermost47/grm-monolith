// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/rolls/HandRollsTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <memory>
#include <vector>
#include "core/feel/answer/LiveConstants.hpp"
#include "core/feel/answer/LiveRhythm.h"
#include "core/rolls/RollConstants.hpp"
#include "core/rolls/RollTurn.h"
#include "core/rolls/Rolls.h"
#include "support/stage/FeelSong.h"

namespace grmtest
{
	namespace
	{
		constexpr unsigned IDEAS = 300;

		bool check(bool ok, const char *what)
		{
			std::printf("    [%s] %s\n", ok ? "ok" : "FAIL", what);
			return ok;
		}

		const std::vector<StrokeSpot> SPOTS{{36, 0.0, 0.4}, {38, 0.5, 0.2}, {40, 0.9, 0.05}, {41, 0.8, 0.05}};
		GrooveSheet halves(const SequencerGrid &grid)
		{
			GrooveSheet base;
			for (int at = 0; at < grid.count(); ++at)
				if (grid.strength(at) <= 1)
					base.add({static_cast<double>(at), 36, 0.8f, 0.0});
			return base;
		}
		std::unique_ptr<GrooveSheet> rollsOf(const SequencerGrid &grid, double seconds, unsigned idea, const GrooveSheet &base)
		{
			const SeededChance chance{(0xCBF29CE484222325ull ^ idea) * 0x100000001B3ull};
			const StrokeParts parts(SPOTS.data(), static_cast<int>(SPOTS.size()), chance);
			auto found = std::make_unique<GrooveSheet>();
			Rolls(grid, parts, seconds, chance).towards(base, *found);
			return found;
		}

		bool goSomewhere()
		{
			const SequencerGrid grid{SequencerGrid::common, false, 2};
			const auto base = halves(grid);
			bool arrive = true, free = true, grow = true, begins = true;
			int closing = 0, inside = 0;
			double finest = 1.0;
			for (unsigned idea = 0; idea < IDEAS; ++idea)
			{
				std::map<int, std::vector<GrooveStroke>> all;
				const auto found = rollsOf(grid, 0.125, idea, base);
				for (const auto &one : *found)
					all[one.roll].push_back(one);
				for (const auto &[id, strokes] : all)
				{
					const double apart = strokes[1].at - strokes[0].at, end = strokes.back().at + apart;
					finest = std::min(finest, apart);
					arrive &= std::abs(end - std::round(end)) < 1.0e-6 && grid.strength(static_cast<int>(std::lround(end)) % grid.count()) <= 1;
					(end >= grid.count() - 0.01 ? closing : inside) += 1;
					grow &= strokes.back().velocity > 1.5f * strokes.front().velocity && strokes.back().velocity < 0.9f;
					begins &= strokes.front().start;
					for (const auto &one : strokes)
						free &= std::none_of(base.begin(), base.end(), [&](const GrooveStroke &w) { return std::abs(w.at - one.at) < roll::SAME_PLACE; });
				}
			}
			std::printf("    at 120: %.2f steps apart; of %u ideas, %d close the loop and %d a beat inside it\n", finest, IDEAS, closing, inside);
			bool ok = check(finest == 0.5, "thirty-seconds");
			ok &= check(arrive && closing == static_cast<int>(IDEAS), "each falls on a beat that is struck, the end of the loop has one in every idea");
			ok &= check(inside > static_cast<int>(IDEAS) / 3 && inside < 5 * static_cast<int>(IDEAS), "other beats, now and then");
			return ok & check(free && grow && begins, "it goes round what is written, from a brush to the stroke it leads to");
		}

		bool asFastAsHands()
		{
			bool ok = true, none = true;
			std::printf("    strokes a second:");
			for (const double bpm : {50.0, 80.0, 100.0, 120.0, 140.0, 160.0, 200.0, 280.0})
			{
				const SequencerGrid grid{SequencerGrid::common, false, 1};
				const double step = 15.0 / bpm;
				const auto found = rollsOf(grid, step, 3, halves(grid));
				double least = 1.0;
				for (int i = 1; i < found->count; ++i)
					if (found->strokes[static_cast<std::size_t>(i)].roll == found->strokes[static_cast<std::size_t>(i - 1)].roll)
						least = std::min(least, (found->strokes[static_cast<std::size_t>(i)].at - found->strokes[static_cast<std::size_t>(i - 1)].at) * step);
				std::printf(" %.0f bpm %.1f", bpm, least < 1.0 ? 1.0 / least : 0.0);
				ok &= least >= 0.053;
				none &= bpm < 280.0 || least > 0.1;
			}
			std::printf("\n");
			return check(ok && none, "never faster than a tabla solo, slower divisions as the tempo rises");
		}

		bool everyMeter()
		{
			bool inside = true;
			int meters = 0;
			for (int meter = 100; meter < 1700; ++meter)
				for (const bool triplets : {false, true})
				{
					if (!SequencerGrid::valid(meter) || SequencerGrid{meter, triplets, 1}.barSteps() > SEQ_BAR_CAPACITY)
						continue;
					const SequencerGrid grid{meter, triplets, 1};
					++meters;
					const auto found = rollsOf(grid, 0.12, static_cast<unsigned>(meter), halves(grid));
					for (const auto &one : *found)
						inside &= one.at >= 0.0 && one.at < grid.count();
				}
			return check(meters > 20 && inside, "in every meter, inside its bars");
		}

		bool whenThereIsRoom()
		{
			RollTurn hand;
			bool ok = check(!hand.plays(1, false, 0.5, 0.9, 0.0, 0.0, 1.0), "nobody goes into the middle of a roll");
			ok &= check(!hand.plays(1, true, 0.5, 0.9, 1.0, 0.0, 1.0) && !hand.plays(1, true, 0.5, 0.45, 0.0, 0.0, 1.0), "not while the others play everywhere, nor in a calm");
			ok &= check(hand.plays(1, true, 0.5, 0.9, 0.0, 3.0, 4.0) && hand.busy(3.5), "in a silence, when the energy is there");
			ok &= check(hand.plays(1, false, 0.5, 0.0, 1.0, 3.75, 4.0) && !hand.busy(4.0), "once begun, it goes to its end");
			ok &= check(!hand.plays(2, true, 0.5, 0.9, 0.0, 4.0, 5.0) && hand.plays(2, true, 0.5, 0.9, 0.0, 19.0, 20.0), "the next one waits for the hand to rest");
			return ok & check(hand.plays(1, true, 0.5, 0.9, 0.0, 3.0, 4.0), "a song that goes back starts afresh");
		}

		// Written on the beats, a middle set high: what it adds has rolls, a shaker has none, a calm one neither.
		bool inASong()
		{
			const auto closest = [](const char *preset, float middle)
			{
				FeelSong song(preset, middle, 1);
				song.write(0, beats(38, 0.0));
				song.play(16.0, 512);
				double least = 8.0, before = -1.0;
				for (const auto &one : song.live->latest(0))
				{
					if (before >= 0.0)
						least = std::min(least, one.at - before);
					before = one.at;
				}
				return least;
			};
			const double daf = closest("Daf", 0.9f), calm = closest("Daf", 0.6f), bells = closest("Ghungroo", 0.9f);
			std::printf("    the closest strokes, in quarters: daf %.3f, calm %.3f, bells %.3f\n", daf, calm, bells);
			return check(daf <= 0.17 && calm > 0.17 && bells > 0.12, "a drum rolls at the fullest, not when it is calm");
		}
	}

	bool HandRollsTest::run()
	{
		bool ok = goSomewhere();
		ok &= asFastAsHands();
		ok &= everyMeter();
		ok &= whenThereIsRoom();
		return ok & inASong();
	}
}
