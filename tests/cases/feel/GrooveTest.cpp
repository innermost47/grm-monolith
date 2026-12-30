// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/feel/GrooveTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>
#include <vector>
#include "core/feel/answer/Groove.h"
#include "core/feel/answer/GrooveConstants.hpp"
#include "core/dice/MelodyDraw.h"
#include "core/feel/answer/Ornaments.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		constexpr unsigned DRAWS = 300;
		constexpr int DEEP = 36, TONE = 38, RIM = 41;
		const std::vector<StrokeSpot> DRUM{{DEEP, 0.05}, {37, 0.25}, {TONE, 0.55}, {39, 0.7}, {40, 0.82}, {RIM, 0.95}};

		bool check(bool ok, const char *what)
		{
			std::printf("    [%s] %s\n", ok ? "ok" : "FAIL", what);
			return ok;
		}

		using Strokes = std::vector<GrooveStroke>;

		Strokes idea(const SequencerGrid &grid, const std::vector<StrokeSpot> &spots, unsigned seed, double seconds, bool threes = true)
		{
			const SeededChance chance{seed};
			const StrokeParts parts(spots.data(), static_cast<int>(spots.size()), chance);
			GrooveSheet base, all;
			Groove(grid, parts, chance).base(base);
			all = base;
			Ornaments(grid, parts, seconds, chance).around(base, all, threes);
			Strokes found(all.begin(), all.end());
			std::sort(found.begin(), found.end(), [](const GrooveStroke &a, const GrooveStroke &b) { return a.at < b.at; });
			return found;
		}

		Strokes played(const Strokes &all, double intensity)
		{
			Strokes some;
			std::copy_if(all.begin(), all.end(), std::back_inserter(some), [&](const GrooveStroke &one) { return one.rank <= Groove::reach(intensity); });
			return some;
		}

		bool offTheSteps(const GrooveStroke &one) { return std::abs(one.at - std::round(one.at)) > 0.01; }

		std::vector<StrokeSpot> ringing(double seconds)
		{
			auto spots = DRUM;
			for (auto &one : spots)
				one.ring = seconds;
			return spots;
		}

		bool standsAlone()
		{
			const SequencerGrid grid{SequencerGrid::common, false, 4};
			bool grounded = true, back = true, few = true, same = true;
			std::set<std::vector<double>> ideas;
			double calm = 0.0, usual = 0.0, full = 0.0;
			for (unsigned seed = 0; seed < DRAWS; ++seed)
			{
				const auto all = idea(grid, DRUM, seed, 0.125);
				const auto low = played(all, 0.0), middle = played(all, 0.5);
				grounded &= !low.empty() && low.front().at == 0.0 && low.front().key <= 37;
				calm += low.size() / (4.0 * DRAWS);
				usual += middle.size() / (4.0 * DRAWS);
				full += played(all, 1.0).size() / (4.0 * DRAWS);
				// Its first bar, twice more.
				for (const auto &one : middle)
					if (one.at < grid.barSteps())
						for (const int bar : {1, 2})
							back &= std::any_of(all.begin(), all.end(), [&](const GrooveStroke &o) { return std::abs(o.at - one.at - bar * grid.barSteps()) < 0.01 && o.key == one.key; });
				std::set<int> keys;
				std::vector<double> places;
				for (const auto &one : middle)
				{
					keys.insert(one.key);
					places.push_back(one.at);
				}
				few &= keys.size() <= 4;
				ideas.insert(places);
				const auto again = idea(grid, DRUM, seed, 0.125);
				same &= again.size() == all.size() && std::equal(again.begin(), again.end(), all.begin(), [](const GrooveStroke &a, const GrooveStroke &b) { return a.at == b.at && a.key == b.key && a.rank == b.rank; });
			}
			std::printf("    calm %.1f, usual %.1f, full %.1f strokes a bar; %d ideas in %u\n", calm, usual, full, static_cast<int>(ideas.size()), DRAWS);
			bool ok = check(grounded, "it always starts from its ground, on one of the deepest strokes");
			ok &= check(back, "the same strokes come back in each bar");
			ok &= check(few, "a few strokes of the drum, not all of them: the ear knows them again");
			ok &= check(calm >= 1.0 && usual > 1.6 * calm && full > 1.4 * usual, "the calmest is a pulse, the fullest a roll of the hands");
			ok &= check(ideas.size() > DRAWS / 2, "another throw, another idea");
			return ok & check(same, "one seed, one rhythm");
		}

		bool comesInOneOrder()
		{
			const SequencerGrid grid{SequencerGrid::common, false, 2};
			bool nested = true, lightLast = true;
			for (unsigned seed = 0; seed < DRAWS; ++seed)
			{
				const auto all = idea(grid, DRUM, seed, 0.125);
				std::size_t before = 0;
				double lowest = 0.0, last = 0.0;
				int lows = 0, lasts = 0;
				for (int i = 0; i <= 10; ++i)
				{
					const auto now = played(all, 0.1 * i);
					nested &= now.size() >= before; // one list, cut further and further
					before = now.size();
				}
				for (const auto &one : all)
					(one.rank < 0.3 ? lowest : last) += grid.strength(static_cast<int>(one.at)), ++(one.rank < 0.3 ? lows : lasts);
				lightLast &= lowest / lows < last / lasts;
			}
			bool ok = check(nested, "the intensity only cuts one list further or sooner");
			return ok & check(lightLast, "the strong places first, those between them last");
		}

		bool leavesWhatRings()
		{
			const SequencerGrid grid{SequencerGrid::common, false, 2};
			std::array<double, 3> strokes{};
			const double rings[]{0.05, 0.4, 1.5};
			for (unsigned seed = 0; seed < DRAWS; ++seed)
				for (std::size_t i = 0; i < 3; ++i)
					strokes[i] += played(idea(grid, ringing(rings[i]), seed, 0.125), 0.6).size() / (2.0 * DRAWS);
			std::printf("    dry %.1f, usual %.1f, long %.1f strokes a bar\n", strokes[0], strokes[1], strokes[2]);
			return check(strokes[0] > 1.1 * strokes[1] && strokes[1] > 1.1 * strokes[2] && strokes[2] > 2.0, "the longer a head rings, the fewer strokes it has, never none");
		}

		bool twoHands()
		{
			bool possible = true;
			std::array<double, 2> strokes{};
			for (unsigned seed = 0; seed < DRAWS; ++seed)
				for (const double bpm : {60.0, 120.0, 200.0, 300.0})
				{
					const SequencerGrid grid{SequencerGrid::common, false, 2};
					const double step = grid.quarters() * SECONDS_PER_MINUTE / bpm;
					const auto all = played(idea(grid, DRUM, seed, step), 1.0);
					(bpm < 100.0 ? strokes[0] : strokes[1]) += bpm == 60.0 || bpm == 300.0 ? all.size() / (2.0 * DRAWS) : 0.0;
					for (std::size_t i = 2; i < all.size(); ++i)
						possible &= bpm > 220.0 || (all[i].at - all[i - 2].at) * step > groove::HAND_SECONDS - 1.0e-6; // past it, the base itself is on the beats and their halves
				}
			std::printf("    at 60: %.1f strokes a bar, at 300: %.1f\n", strokes[0], strokes[1]);
			return check(possible, "no hand comes back sooner than it can") & check(strokes[1] < 0.75 * strokes[0], "the faster the song, the fewer ornaments");
		}

		bool threesForTwo()
		{
			int with = 0, short_ = 0;
			bool whole = true, clear = true, none = true, twos = false;
			const SequencerGrid grid{SequencerGrid::common, false, 2};
			for (unsigned seed = 0; seed < DRAWS; ++seed)
			{
				const auto all = played(idea(grid, DRUM, seed, 0.125), 1.0);
				bool any = false;
				for (std::size_t i = 0; i < all.size(); ++i)
				{
					if (!offTheSteps(all[i]))
						continue;
					any = true;
					short_ += std::abs(std::fmod(all[i].at, 2.0) - 2.0 / 3.0) < 0.01 && i + 1 < all.size() && std::abs(all[i + 1].at - all[i].at - 2.0 / 3.0) < 0.01 ? 1 : 0;
					const int beat = static_cast<int>(all[i].at) / 4 * 4;
					std::vector<double> inside;
					for (const auto &one : all)
						if (one.at >= beat && one.at < beat + 4)
							inside.push_back(one.at - beat);
					// Three over the beat, or its first half and three over the second.
					const auto near = [&](std::initializer_list<double> wanted) { return std::all_of(wanted.begin(), wanted.end(), [&](double w) { return std::any_of(inside.begin(), inside.end(), [&](double in) { return std::abs(in - w) < 0.01; }); }); };
					whole &= near({0.0, 4.0 / 3.0, 8.0 / 3.0}) || near({2.0, 8.0 / 3.0, 10.0 / 3.0});
					clear &= near({2.0, 8.0 / 3.0, 10.0 / 3.0}) || inside.size() == 3;
				}
				with += any ? 1 : 0;
				const auto steps = idea(grid, DRUM, seed, 0.125, false);
				none &= std::none_of(steps.begin(), steps.end(), offTheSteps);
				for (const auto &one : idea({SequencerGrid::common, true, 2}, DRUM, seed, 1.0 / 6.0))
					twos |= std::abs(std::fmod(one.at, 3.0) - 1.5) < 0.01;
			}
			std::printf("    three for two in %.0f %% of the ideas of two bars, %d on half a beat\n", 100.0 * with / DRAWS, short_);
			bool ok = check(with > static_cast<int>(DRAWS) / 4 && with < static_cast<int>(DRAWS) * 9 / 10 && short_ > 0, "triplets on a grid of sixteenths, of both lengths, and not in every idea");
			ok &= check(whole && clear, "whole ones, that nothing crosses, back on the next beat");
			ok &= check(none, "none where only steps can be written");
			return ok & check(twos, "and two for three on a grid of triplets");
		}

		bool everyMeterAndKit()
		{
			bool inside = true, starts = true, own = true;
			for (int meter = 100; meter < 1700; ++meter)
				for (const bool triplets : {false, true})
				{
					if (!SequencerGrid::valid(meter) || SequencerGrid{meter, triplets, 1}.barSteps() > SEQ_BAR_CAPACITY)
						continue;
					SequencerGrid grid{meter, triplets, 3};
					grid.bars = std::min(3, grid.mostBars());
					for (std::size_t kit = 1; kit <= DRUM.size(); ++kit)
					{
						const std::vector<StrokeSpot> spots(DRUM.begin(), DRUM.begin() + static_cast<std::ptrdiff_t>(kit));
						const auto all = idea(grid, spots, static_cast<unsigned>(meter) + static_cast<unsigned>(kit), 0.12);
						starts &= !all.empty() && all.front().at == 0.0 && all.front().rank == 0.0;
						for (const auto &one : all)
						{
							inside &= one.at >= 0.0 && one.at < grid.count();
							own &= std::any_of(spots.begin(), spots.end(), [&](const StrokeSpot &s) { return s.key == one.key; });
						}
					}
				}
			return check(inside && starts, "every meter has its rhythm, from its first beat") & check(own, "a drum of one stroke, of two, of six: only its own");
		}

		// As the dice throw it.
		bool thrown()
		{
			const SequencerGrid grid{SequencerGrid::common, false, 2};
			int threes = 0;
			bool alone = true, steps = true;
			for (unsigned seed = 0; seed < DRAWS; ++seed)
				for (const bool loose : {false, true})
				{
					MelodyDraw draw(grid, seed);
					draw.pace(0.125);
					draw.feel(1.0);
					if (loose)
						draw.loosen();
					const auto drawn = draw.strokes(DRUM);
					steps &= loose || draw.between().empty();
					threes += draw.between().empty() ? 0 : 1;
					for (const auto &one : draw.between())
						alone &= offTheSteps(one) && one.velocity > 0.0f && one.at < grid.count();
				}
			return check(steps && alone && threes > static_cast<int>(DRAWS) / 6, "thrown on steps, all is on them; on a roll, triplets stand between");
		}
	}

	bool GrooveTest::run()
	{
		bool ok = standsAlone();
		ok &= comesInOneOrder();
		ok &= leavesWhatRings();
		ok &= twoHands();
		ok &= threesForTwo();
		ok &= everyMeterAndKit();
		return ok & thrown();
	}
}
