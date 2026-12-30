// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/feel/HandTimingTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
#include "core/feel/PocketEar.h"
#include "core/feel/answer/StrokeTiming.h"
#include "core/feel/answer/WrittenHands.h"
#include "support/stage/FeelSong.h"

namespace grmtest
{
	namespace
	{
		constexpr double QUARTER = 0.5, MS = 1000.0; // seconds of a quarter
		constexpr int WIDE = 1, NARROW = 0;

		bool check(bool ok, const char *what)
		{
			std::printf("    [%s] %s\n", ok ? "ok" : "FAIL", what);
			return ok;
		}

		// Eighths or sixteenths of a hand that is `late` seconds behind, its off-beats `swing` quarters later.
		FeelFigure played(double quarters, double step, double late, double swing = 0.0, double uneven = 0.0)
		{
			FeelFigure figure;
			int i = 0;
			for (double at = 0.0; at < quarters; at += step, ++i)
				figure.add(at + (i % 2 == 1 ? swing : 0.0) + (late + (i % 3 - 1) * uneven) / QUARTER, 0.6f);
			return figure;
		}
		Pocket heard(const FeelFigure &figure, double now = 16.0, double doubt = timing::KNOWN_DOUBT) { return PocketEar::listen(figure, {}, 0.0, now, QUARTER, doubt); }

		bool hearsTheWay()
		{
			const auto straight = heard(played(16.0, 0.5, 0.0)), late = heard(played(16.0, 0.5, 0.022)), early = heard(played(16.0, 0.5, -0.022));
			const auto unknown = heard(played(16.0, 0.5, 0.022), 16.0, timing::UNKNOWN_DOUBT), after = heard(played(16.0, 0.5, 0.022), 64.0);
			const auto shuffle = heard(played(16.0, 0.5, 0.0, 1.0 / 6.0)), sixteenths = heard(played(16.0, 0.25, 0.0, 1.0 / 12.0));
			const auto tight = heard(played(16.0, 0.5, 0.0, 0.0, 0.001)), free = heard(played(16.0, 0.5, 0.0, 0.0, 0.028));
			std::printf("    22 ms behind: %.1f ms, ahead: %.1f, through an unknown machine: %.1f; a shuffle of 0.167: %.3f, sixteenths of 0.083: %.3f; steady %.2f, free %.2f\n",
				MS * late.lag, MS * early.lag, MS * unknown.lag, shuffle.eighths, sixteenths.sixteenths, tight.loose, free.loose);
			bool ok = check(straight.lag == 0.0 && straight.eighths == 0.0 && straight.sixteenths == 0.0, "right on the beat, nothing moves");
			ok &= check(late.lag > 0.010 && late.lag <= timing::MOST_LAG && early.lag < -0.010, "behind or ahead, the others go with him");
			ok &= check(unknown.lag < 0.006, "what the machine may have added is not his");
			ok &= check(after.lag == late.lag, "a long silence keeps his habits");
			ok &= check(shuffle.eighths > 0.11 && shuffle.eighths <= timing::SHUFFLE && sixteenths.sixteenths > 0.05 && straight.eighths == 0.0, "his swing is heard, on the eighths or inside them");
			ok &= check(tight.loose < 0.8 && free.loose > 1.2, "a steady hand makes steady hands, a free one frees them");
			return ok & check(heard({}).lag == 0.0 && heard({}).loose == 1.0, "nobody yet: a usual hand");
		}

		bool swings()
		{
			const Pocket pocket{0.0, 1.0 / 6.0, 0.0, 1.0};
			bool ok = check(PocketEar::swing(pocket, {}, 4.0) == 0.0 && std::abs(PocketEar::swing(pocket, {}, 4.5) - 1.0 / 6.0) < 1.0e-9, "the beat stays, its second half waits");
			bool order = true;
			double before = -1.0;
			for (int i = 0; i < 64; ++i)
			{
				const double at = i * 0.125, there = at + PocketEar::swing(pocket, {}, at);
				order &= there > before;
				before = there;
			}
			ok &= check(order, "nothing overtakes anything, down to the thirty-seconds");
			return ok & check(PocketEar::swing(pocket, {SequencerGrid::common, true, 1}, 0.5) == 0.0 && PocketEar::swing(pocket, {}, 1.0 / 3.0) == 0.0, "three for two swing already");
		}

		std::vector<double> phrase(double loose, const Pocket &pocket, double rising = 0.0)
		{
			StrokeTiming timing;
			std::vector<double> away;
			const double force[]{0.9, 0.25, 0.4, 0.25, 0.7, 0.25, 0.8, 0.3};
			for (int i = 0; i < 64; ++i)
				away.push_back(timing.place({i * 0.25, i * 0.25, force[i % 8], i % 4 == 0 ? 1 : 0, i % 3 * 0.4}, {}, pocket, loose, rising, QUARTER) * QUARTER);
			return away;
		}

		bool playsAsAHand()
		{
			const auto one = phrase(0.5, {}), again = phrase(0.5, {}), wide = phrase(1.0, {}), grid = phrase(0.0, {0.015, 0.1, 0.0, 1.0}), up = phrase(0.5, {}, 1.0);
			const auto ends = std::minmax_element(one.begin(), one.end());
			double sum = 0.0, light = 0.0, firm = 0.0, risen = 0.0, spread = 0.0, wider = 0.0;
			bool bars = true;
			for (std::size_t i = 0; i < one.size(); ++i)
			{
				sum += one[i] / static_cast<double>(one.size());
				(i % 2 == 1 ? light : firm) += one[i] / 32.0;
				risen += up[i] / static_cast<double>(one.size());
				bars &= i % 16 != 0 || (one[i] >= 0.0 && up[i] >= 0.0);
			}
			for (std::size_t i = 0; i < one.size(); ++i)
			{
				spread += std::abs(one[i] - sum);
				wider += std::abs(wide[i] - 2.0 * sum);
			}
			std::printf("    from %.1f to %.1f ms, %.1f in the middle; light ones %.1f, firm ones %.1f; as it rises %.1f\n", MS * *ends.first, MS * *ends.second, MS * sum, MS * light, MS * firm, MS * risen);
			bool ok = check(one == again, "nothing is drawn by lot: the same phrase is the same playing");
			ok &= check(*ends.second - *ends.first > 0.004 && *ends.second < 0.030 && *ends.first >= -timing::MOST_EARLY, "strokes land beside the grid, as far as a hand goes");
			ok &= check(std::abs(sum) < 0.006 && light > firm, "round it, and a light stroke falls behind a firm one");
			ok &= check(risen < sum - 0.003, "a rising energy pushes");
			ok &= check(bars, "nobody is there before the bar");
			ok &= check(wider > 1.4 * spread, "looser goes further");
			return ok & check(std::all_of(grid.begin(), grid.end(), [](double away) { return away == 0.0; }), "at 0 it is the grid, whatever is heard");
		}

		// A chord on one head is one gesture; the two heads of a Dha are nearly one; a flood of strokes stays in order.
		bool staysTogether()
		{
			StrokeTiming timing;
			const auto place = [&](double at, int head, double landing, double force) { return timing.place({at, at, force, head, landing}, {}, {}, 1.0, 0.0, QUARTER); };
			place(0.25, NARROW, 0.9, 0.9);
			const double one = place(0.5, NARROW, 0.1, 0.8), chord = place(0.5, NARROW, 0.9, 0.3), other = place(0.5, WIDE, 0.0, 0.8);
			std::printf("    the other hand: %.1f ms\n", MS * QUARTER * (other - one));
			bool ok = check(one == chord, "two keys of one head at one moment stay together");
			ok &= check(other != one && std::abs(other - one) * QUARTER < 0.015, "the two hands are nearly together, never quite");
			double before = -1.0;
			bool order = true;
			for (int i = 0; i < 200; ++i)
			{
				const double at = 1.0 + i * 0.04, landed = at + place(at, NARROW, i % 2, i % 5 * 0.2);
				order &= landed > before;
				before = landed;
			}
			return ok & check(order, "whatever moves them, strokes keep their order");
		}

		// The tracks ask for their strokes, the hand has already said when.
		bool waitsOrGoesAhead()
		{
			WrittenHands hands;
			hands.prepare(48000.0);
			std::vector<int> struck, left;
			int now = 0;
			const auto run = [&](int samples)
			{
				for (int i = 0; i < samples; ++i, ++now)
					hands.tick([&](int, const HandedStroke &) { struck.push_back(now); }, [&](int, int, bool) { left.push_back(now); });
			};
			const HandedStroke stroke{60, 0.5f};
			bool ok = check(!hands.take(0, 60, stroke) && !hands.lift(0, 60, false), "what nobody spoke of goes through");
			hands.delay(0, 60, false, 100, 50);
			run(50);
			ok &= check(hands.take(0, 60, stroke) && !hands.lift(1, 60, false), "asked for, it waits");
			run(10);
			ok &= check(hands.lift(0, 60, false), "let go meanwhile, it keeps its length");
			run(500);
			ok &= check(struck == std::vector<int>{150} && left == std::vector<int>{160} && hands.idle(), "it lands when the hand said, and lasts as long as written");
			hands.ahead(0, 60, false, 100);
			run(100);
			ok &= check(hands.lift(0, 60, false) && hands.take(0, 60, stroke) && hands.idle(), "struck before, its place asks for nothing more");
			ok &= check(!hands.lift(0, 60, false), "and its end is its own");
			struck.clear();
			left.clear();
			hands.ahead(0, 60, false, 100);
			run(2000);
			ok &= check(struck.empty() && left.size() == 1 && hands.idle(), "never asked for, it is let go");
			hands.delay(0, 60, false, 100, 0);
			hands.take(0, 60, stroke);
			hands.clear();
			run(500);
			return ok & check(struck.empty(), "a stop leaves no hand on its way");
		}

		// Where the strokes written on the beats are heard, in seconds after them.
		std::vector<double> landings(const std::vector<float> &heard)
		{
			std::vector<double> all;
			for (int beat = 1; beat < 8; ++beat)
			{
				const int place = static_cast<int>(beat * 2.0 * PhraseStage::QUARTER_SAMPLES), from = place - 2000, to = std::min<int>(place + 3000, static_cast<int>(heard.size()) - 2);
				const auto edge = [&](int i) { return std::abs(heard[static_cast<std::size_t>(i + 1)] - 2.0f * heard[static_cast<std::size_t>(i)] + heard[static_cast<std::size_t>(i - 1)]); };
				float most = 0.0f;
				for (int i = from; i < to; ++i)
					most = std::max(most, edge(i));
				int at = from;
				while (at < to && edge(at) < 0.3f * most)
					++at;
				all.push_back((at - place) / static_cast<double>(DEFAULT_SAMPLE_RATE));
			}
			return all;
		}

		bool isHeard()
		{
			const auto hear = [](float loose, int block)
			{
				FeelSong song("Tabla", 0.5f, 1, loose);
				song.write(0, beats(38, 0.0));
				return song.play(16.0, block);
			};
			const auto grid = landings(hear(0.0f, 256)), hand = landings(hear(1.0f, 256)), other = landings(hear(1.0f, 64));
			double moved = 0.0, most = 0.0;
			bool ahead = false, same = true;
			std::printf("    on the grid / by hand, ms:");
			for (std::size_t i = 0; i < grid.size(); ++i)
			{
				const double away = hand[i] - grid[i];
				std::printf(" %.1f/%.1f", MS * grid[i], MS * hand[i]);
				moved += std::abs(away);
				most = std::max(most, std::abs(away));
				ahead |= away < -0.001;
				same &= std::abs(hand[i] - other[i]) < 1.0e-9;
			}
			std::printf("\n");
			bool ok = check(moved > 0.003 && most < 0.040, "the written strokes are heard beside the grid");
			ok &= check(ahead, "some of them before their place");
			return ok & check(same, "at the same moment whatever the size of the blocks");
		}
	}

	bool HandTimingTest::run()
	{
		bool ok = hearsTheWay();
		ok &= swings();
		ok &= playsAsAHand();
		ok &= staysTogether();
		ok &= waitsOrGoesAhead();
		return ok & isHeard();
	}
}
