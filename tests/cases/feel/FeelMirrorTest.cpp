// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/feel/FeelMirrorTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
#include "core/feel/EchoEar.h"
#include "core/feel/FigureEar.h"
#include "core/feel/FigureHold.h"
#include "core/feel/GaitEar.h"
#include "core/feel/GaitHold.h"
#include "core/feel/answer/LiveRhythm.h"
#include "core/feel/PocketEar.h"
#include "core/feel/PulseEar.h"
#include "core/feel/StopEar.h"
#include "support/stage/FeelSong.h"

namespace grmtest
{
	namespace
	{
		constexpr double QUARTER = 0.5; // seconds
		using Beats = std::vector<std::pair<double, float>>; // quarters, force
		const Beats TRESILLO{{0.0, 1.0f}, {0.75, 0.6f}, {1.5, 0.9f}, {2.5, 0.7f}, {3.25, 0.8f}};

		bool check(bool ok, const char *what)
		{
			std::printf("    [%s] %s\n", ok ? "ok" : "FAIL", what);
			return ok;
		}

		// A hand that is never twice the same, and yet the same at each run.
		double wobble(int i)
		{
			const double far = std::sin(12.9898 * i + 78.233) * 43758.5453;
			return 2.0 * (far - std::floor(far)) - 1.0;
		}

		void show(const char *what, const RhythmFigure &figure)
		{
			std::printf("      %s:", what);
			for (int i = 0; i < figure.cells; ++i)
				if (figure.force[static_cast<std::size_t>(i)] > 0.0f)
					std::printf(" %.2f=%.2f", i / 12.0, figure.force[static_cast<std::size_t>(i)]);
			std::printf("\n");
		}

		struct Playing
		{
			FeelFigure trail;
			int strokes = 0;
			// late, uneven: seconds. swing: quarters, of the second half of each beat.
			void figure(const Beats &beats, double length, double from, double to, double uneven = 0.0, double late = 0.0, double swing = 0.0, double quarter = QUARTER)
			{
				for (double start = from; start < to; start += length)
					for (const auto &[at, force] : beats)
						if (start + at < to)
						{
							const double beat = std::floor(at), place = at - beat, swung = swing == 0.0 ? place : place < 0.5 ? place * (1.0 + 2.0 * swing) : 0.5 + swing + (place - 0.5) * (1.0 - 2.0 * swing);
							trail.add(std::max(0.0, start + beat + swung + (late + uneven * wobble(strokes)) / quarter), force * static_cast<float>(1.0 + 0.12 * wobble(strokes + 500)));
							++strokes;
						}
			}
		};

		HeardFigure heard(const FeelFigure &trail, double now, const SequencerGrid &grid = {}, double quarter = QUARTER)
		{
			return FigureEar::listen(trail, grid, 0.0, now, quarter, PocketEar::listen(trail, grid, 0.0, now, quarter, 0.0));
		}
		Pulse pulse(const FeelFigure &trail, double now, const SequencerGrid &grid = {}, double quarter = QUARTER)
		{
			return PulseEar::listen(trail, grid, 0.0, now, quarter, PocketEar::listen(trail, grid, 0.0, now, quarter, 0.0));
		}
		bool holds(const RhythmFigure &figure, const Beats &beats)
		{
			int places = 0;
			for (int i = 0; i < figure.cells; ++i)
				places += figure.force[static_cast<std::size_t>(i)] > 0.0f ? 1 : 0;
			return places == static_cast<int>(beats.size()) && std::all_of(beats.begin(), beats.end(), [&](const auto &one) { return figure.at(std::llround(one.first * RhythmFigure::PER_QUARTER)) > 0.0f; });
		}
		bool taken(const HeardFigure &one) { return one.cycles >= mirror::CYCLES && one.sure >= mirror::ENTER && one.bars >= mirror::FIRST_BARS; }

		bool findsWhatComesBack()
		{
			bool ok = true;
			{
				Playing once, twice;
				once.figure(TRESILLO, 4.0, 0.0, 4.0, 0.010);
				twice.figure(TRESILLO, 4.0, 0.0, 8.0, 0.010);
				const auto one = heard(once.trail, 4.0), two = heard(twice.trail, 8.0);
				std::printf("    played once: %.2f, twice: %.2f over %.0f bars\n", one.sure, two.sure, two.bars);
				ok &= check(!taken(one), "a figure played once says nothing");
				ok &= check(taken(two) && holds(two.figure, TRESILLO), "played twice, it is known, place by place");
			}
			for (const double bpm : {40.0, 90.0, 160.0, 240.0})
			{
				const double quarter = 60.0 / bpm;
				Playing late, swung;
				late.figure(TRESILLO, 4.0, 0.0, 16.0, 0.008, 0.025, 0.0, quarter);
				swung.figure(TRESILLO, 4.0, 0.0, 16.0, 0.006, 0.0, 0.14, quarter);
				const auto a = heard(late.trail, 16.0, {}, quarter), b = heard(swung.trail, 16.0, {}, quarter);
				std::printf("    %.0f BPM, behind the beat: %.2f, with a swing: %.2f\n", bpm, a.sure, b.sure);
				show("behind", a.figure);
				show("swing", b.figure);
				ok &= check(taken(a) && holds(a.figure, TRESILLO) && taken(b) && holds(b.figure, TRESILLO), "his delay and his swing do not blur it");
			}
			{
				Playing half, two, across;
				half.figure({{0.0, 0.9f}, {0.75, 0.6f}, {1.5, 0.8f}}, 2.0, 0.0, 8.0, 0.008);
				const Beats longer{{0.0, 1.0f}, {1.5, 0.7f}, {2.75, 0.8f}, {4.5, 0.9f}, {5.25, 0.6f}, {7.0, 0.8f}};
				two.figure(longer, 8.0, 0.0, 16.0, 0.008);
				across.figure({{0.0, 1.0f}, {0.5, 0.6f}, {1.25, 0.8f}, {2.0, 0.7f}}, 4.0, 3.0, 19.0, 0.008); // it starts on the last beat
				const auto a = heard(half.trail, 8.0), b = heard(two.trail, 16.0), c = heard(across.trail, 16.0);
				std::printf("    lengths found: %.1f, %.1f and %.1f quarters\n", a.figure.cells / 12.0, b.figure.cells / 12.0, c.figure.cells / 12.0);
				ok &= check(taken(a) && a.figure.cells == 24 && taken(b) && b.figure.cells == 96 && holds(b.figure, longer), "half a bar, two bars: the shortest that explains it");
				show("across", c.figure);
				ok &= check(taken(c) && c.figure.at(36) > 0.9f && c.figure.at(3) > 0.0f && c.figure.at(12) > 0.0f, "one that steps over the bar line");
			}
			{
				Playing seven, twelve, threes;
				const SequencerGrid seventh{708, false, 1}, blues{1208, false, 1}, triplets{SequencerGrid::common, true, 1};
				const Beats uneven{{0.0, 1.0f}, {1.0, 0.7f}, {1.75, 0.6f}, {2.0, 0.9f}, {3.0, 0.7f}}, shuffled{{0.0, 1.0f}, {1.0, 0.6f}, {1.5, 0.9f}, {4.0, 0.8f}, {5.5, 0.7f}};
				const Beats three{{0.0, 1.0f}, {2.0 / 3.0, 0.7f}, {4.0 / 3.0, 0.9f}, {3.0, 0.8f}, {10.0 / 3.0, 0.6f}};
				seven.figure(uneven, 3.5, 0.0, 10.5, 0.008);
				twelve.figure(shuffled, 6.0, 0.0, 18.0, 0.008);
				threes.figure(three, 4.0, 0.0, 12.0, 0.008);
				const auto a = heard(seven.trail, 10.5, seventh), b = heard(twelve.trail, 18.0, blues), c = heard(threes.trail, 12.0, triplets);
				ok &= check(taken(a) && holds(a.figure, uneven) && taken(b) && holds(b.figure, shuffled) && taken(c) && holds(c.figure, three), "7/8, 12/8, three for two");
			}
			{
				Playing even, long_, noise;
				even.figure({{0.0, 0.8f}, {0.25, 0.7f}, {0.5, 0.75f}, {0.75, 0.7f}}, 1.0, 0.0, 16.0, 0.008);
				long_.figure({{0.0, 0.7f}}, 4.0, 0.0, 16.0, 0.01); // a voice, a bow: one attack a bar
				for (int i = 0; i < 64; ++i)
					noise.trail.add(0.25 * i + 0.12 * wobble(i), 0.5f + 0.4f * static_cast<float>(wobble(i + 99)));
				const auto a = heard(even.trail, 16.0), b = heard(long_.trail, 16.0), c = heard(noise.trail, 16.0);
				std::printf("    even strokes %.2f, long notes %.2f, anything %.2f\n", a.sure, b.sure, c.sure);
				ok &= check(!taken(a) && !taken(b) && !taken(c) && !taken(heard({}, 16.0)), "an even flow, long notes, anything, nothing: no figure is made up");
			}
			return ok;
		}

		bool holdsOn()
		{
			const Beats close{{0.0, 1.0f}, {0.75, 0.6f}, {1.5, 0.9f}, {2.75, 0.7f}, {3.25, 0.8f}}, other{{0.0, 0.8f}, {0.5, 1.0f}, {1.75, 0.8f}, {2.25, 0.9f}, {3.5, 0.7f}};
			Playing him;
			him.figure(TRESILLO, 4.0, 0.0, 12.0, 0.008);
			him.figure(close, 4.0, 12.0, 16.0, 0.008);
			him.figure(TRESILLO, 4.0, 16.0, 20.0, 0.008);
			him.figure(other, 4.0, 20.0, 36.0, 0.008);
			FigureHold hold;
			std::vector<double> weights;
			std::vector<unsigned> names;
			for (int bar = 1; bar <= 24; ++bar)
			{
				const double now = 4.0 * bar;
				const auto pocket = PocketEar::listen(him.trail, {}, 0.0, now, QUARTER, 0.0);
				hold.turn(heard(him.trail, now), 0, hold.source() == FigureHold::NOBODY ? -1.0 : FigureEar::agrees(hold.figure(), him.trail, {}, 0.0, now, QUARTER, pocket));
				weights.push_back(hold.weight());
				names.push_back(hold.identity());
				std::printf(" %u:%.2f", hold.identity(), hold.weight());
			}
			std::printf("\n");
			const auto after = [&](int bar) { return static_cast<std::size_t>(bar - 1); };
			bool ok = check(weights[after(1)] == 0.0 && weights[after(2)] == 1.0, "taken up once it has come back, on a first beat");
			ok &= check(names[after(5)] == names[after(2)] && weights[after(5)] == 1.0, "one bar that goes elsewhere does not take it away");
			ok &= check(names[after(9)] != names[after(2)] && *std::min_element(weights.begin() + 1, weights.begin() + 9) > 0.4, "another one that insists takes its place, without a hole");
			ok &= check(weights[after(12)] == 1.0 && weights[after(14)] < 1.0 && weights[after(14)] > 0.0 && weights.back() == 0.0, "he stops: it stays for some bars, then goes little by little");
			return ok;
		}

		bool feelsThePulse()
		{
			Playing square, syncope, free, run, late;
			square.figure({{0.0, 0.8f}, {0.5, 0.6f}}, 1.0, 0.0, 16.0, 0.010);
			syncope.figure({{0.25, 0.8f}, {1.75, 0.7f}, {2.75, 0.9f}, {3.25, 0.6f}}, 4.0, 0.0, 16.0, 0.010);
			late.figure({{0.0, 0.8f}, {0.5, 0.6f}}, 1.0, 0.0, 16.0, 0.010, 0.060);
			double at = 0.0;
			for (int i = 0; at < 16.0; ++i, at += 0.47 + 0.21 * wobble(i))
				free.trail.add(at, 0.6f);
			run.figure({{0.0, 0.8f}, {0.125, 0.6f}, {0.25, 0.7f}, {0.375, 0.6f}}, 0.5, 8.0, 16.0, 0.006);
			const auto a = pulse(square.trail, 16.0), b = pulse(syncope.trail, 16.0), c = pulse(free.trail, 16.0), d = pulse(run.trail, 16.0), e = pulse(late.trail, 16.0), none = pulse({}, 16.0);
			std::printf("    clear / floating: square %.2f/%.2f, syncope %.2f/%.2f, behind %.2f/%.2f, free %.2f/%.2f; a run %.2f\n", a.clear, a.floating, b.clear, b.floating, e.clear, e.floating, c.clear, c.floating, d.running);
			bool ok = check(a.clear > 0.6 && b.clear > 0.5 && e.clear > 0.6, "square, off the beat or behind it: what comes back is clear");
			ok &= check(c.floating > 0.45 && c.clear < 0.3 && a.floating < 0.15 && b.floating < 0.15, "free, it floats");
			ok &= check(d.running > 0.8 && a.running == 0.0 && d.floating == 0.0, "sixteen strokes a second are a run, and firm");
			ok &= check(none.clear == 0.0 && none.floating == 0.0, "nobody: nothing");
			return ok & check(pulse(square.trail, 40.0).clear < 0.05, "and it is forgotten once he has gone");
		}

		bool hearsHimStop()
		{
			struct Case
			{
				const char *what;
				double every, held, after, wanted; // seconds; wanted: below 0 for no stop
				bool pedal;
			};
			bool ok = true;
			for (const auto &one : {Case{"keys left in full flight", 0.125, 0.06, 0.05, 1.0, false}, {"eighths left the same way", 0.25, 0.12, 0.10, 1.0, false}, {"a last note held", 0.125, 0.06, 1.5, -1.0, false}, {"a last note, longer than the others, then let go", 0.25, 0.12, 0.45, -1.0, false}, {"the pedal is down", 0.125, 0.06, 0.05, -1.0, true}})
			{
				StopEar ear;
				double stopped = -1.0, last = 0.0;
				int early = 0;
				for (int step = 0; step < 900; ++step)
				{
					const double at = 0.01 * step, turn = std::floor(at / one.every + 1.0e-6);
					const bool playing = at < 4.0, down = one.pedal || (playing && at < 4.0 - one.every ? at - turn * one.every < one.held : at >= last && at < last + one.after);
					if (playing && at - turn * one.every < 0.005)
					{
						ear.struck(at);
						last = at;
					}
					ear.hold(at, down);
					if (ear.stops(at))
						{
						early += at < 4.0 ? 1 : 0;
						stopped = at;
					}
				}
				std::printf("    %s: %.2f s after the last stroke\n", one.what, stopped < 0.0 ? -1.0 : stopped - last);
				ok &= check(early == 0 && (one.wanted < 0.0 ? stopped < 0.0 : stopped > last && stopped - last < 2.5 * one.every + 0.1), one.what);
			}
			// Strings: struck eight times, then muted, or left to ring. Then a phrase that breathes every bar.
			for (const bool muted : {true, false})
			{
				StopEar ear;
				double stopped = -1.0;
				for (int w = 0; w < 700; ++w)
				{
					const double at = 0.01 * w, last = std::min(3.75, std::floor(at / 0.25) * 0.25), since = at - last;
					if (since < 0.005 && at < 3.8)
						ear.struck(at);
					double level = std::exp(-since / 0.9) * (0.75 + 0.25 * std::abs(std::sin(40.0 * at)));
					if (muted && at > 4.0)
						level *= std::exp(-(at - 4.0) / 0.012);
					ear.sound(at, level + 0.0005, 0.01);
					if (ear.stops(at))
						stopped = at;
				}
				ok &= check(muted ? stopped > 4.0 && stopped < 4.4 : stopped < 0.0, muted ? "muted strings are a stop" : "strings that ring on are none");
			}
			StopEar breathing;
			int stops = 0;
			for (int step = 0; step < 1600; ++step)
			{
				const double at = 0.01 * step, inBar = std::fmod(at, 2.0);
				const bool plays = inBar < 1.4, down = plays && std::fmod(at, 0.125) < 0.07;
				if (plays && std::fmod(at + 1.0e-9, 0.125) < 0.0099)
					breathing.struck(at);
				breathing.hold(at, down);
				stops += breathing.stops(at) && at > 2.0 ? 1 : 0;
			}
			std::printf("    a rest in each bar: %d stops after the first bar\n", stops);
			return ok & check(stops == 0, "a rest that his phrase has had already is a breath");
		}

		bool knowsItsEcho()
		{
			EchoEar room, player;
			int taken = 0, mistaken = 0;
			for (int i = 0; i < 64; ++i)
			{
				const double at = 0.25 * i + 0.01 * wobble(i);
				room.played(at);
				taken += room.heard(at + 0.021 + 0.004 * (i % 2)) ? 1 : 0;
				player.played(at);
				if (i % 3 != 0) // he plays with them, as a hand does, and not on all they play
					mistaken += player.heard(at + 0.030 + 0.022 * wobble(i + 7)) ? 1 : 0;
			}
			std::printf("    %d strokes of 64 known as theirs, %d of a musician taken for theirs\n", taken, mistaken);
			return check(taken > 48, "what comes back from the loudspeakers is not a musician") & check(mistaken == 0, "a musician who plays with them is not an echo");
		}
	}

	namespace
	{
		// One stroke every so many quarters, from a bar to another; now and then two that touch, or a hole.
		void steady(Playing &hand, double every, double from, double to, double quarter, bool adorned = false)
		{
			int i = 0;
			for (double at = from; at < to - 1.0e-9; at += every, ++i)
			{
				if (adorned && i % 7 == 3)
					continue;
				hand.trail.add(std::max(0.0, at + 0.006 * wobble(i) / quarter), 0.6f);
				if (adorned && i % 5 == 2)
					hand.trail.add(at + 0.045 / quarter, 0.4f);
			}
		}

		// Twice as fast, half as fast: whatever the tempo, the meter and the ornaments, and never for a moment only.
		bool feelsTheGait()
		{
			bool ok = true;
			for (const double bpm : {40.0, 60.0, 90.0, 120.0, 170.0, 220.0})
			{
				const double quarter = 60.0 / bpm, plain = GaitEar::plain(quarter);
				ok &= check(plain * quarter >= mirror::SHORTEST && plain * quarter <= mirror::LONGEST, "a plain speed that a hand can call plain");
				for (const auto &[every, wanted] : {std::pair{plain, 0}, {0.5 * plain, 1}, {2.0 * plain, -1}})
				{
					Playing hand;
					steady(hand, every, 0.0, 16.0, quarter, every <= plain);
					GaitHold hold;
					for (double bar = 4.0; bar <= 16.0; bar += 4.0)
						hold.turn(GaitEar::listen(hand.trail, 4.0, bar, quarter));
					std::printf("    %.0f BPM, every %.3f: %+.2f, gait %+d\n", bpm, every, GaitEar::listen(hand.trail, 4.0, 16.0, quarter), hold.gait());
					ok &= check(hold.gait() == wanted, "the gait of the hand");
				}
			}
			for (const double bar : {3.5, 6.0, 3.0})
			{
				Playing hand;
				steady(hand, 0.25, 0.0, 4.0 * bar, QUARTER);
				GaitHold hold;
				hold.turn(GaitEar::listen(hand.trail, bar, 2.0 * bar, QUARTER));
				ok &= check(hold.gait() == 1, "in 7/8, 12/8, 3/4 too");
			}
			{
				// Few strokes, and not slow: some come as close as before. A slow line keeps its gait under one grace note.
				Playing holes, slow;
				for (double bar = 0.0; bar < 16.0; bar += 4.0)
					for (const double at : {0.0, 1.5, 2.0, 3.5})
						holes.trail.add(bar + at, 0.7f);
				for (double at = 0.0; at < 16.0; at += 1.0)
				{
					slow.trail.add(at, 0.7f);
					if (std::fmod(at, 4.0) == 2.0)
						slow.trail.add(at + 0.85, 0.4f);
				}
				GaitHold same, half, back;
				back.turn(-1.0);
				for (double bar = 4.0; bar <= 16.0; bar += 4.0)
				{
					same.turn(GaitEar::listen(holes.trail, 4.0, bar, QUARTER));
					half.turn(GaitEar::listen(slow.trail, 4.0, bar, QUARTER));
				}
				back.turn(GaitEar::listen(holes.trail, 4.0, 8.0, QUARTER));
				ok &= check(same.gait() == 0 && half.gait() == -1 && back.gait() == 0, "a rhythm full of holes is not a slow one");
			}
			{
				// Triplets sit between two gaits: they leave him where he is. A run is no gait. Two bars of silence, and he is himself again.
				Playing threes, run, eighths;
				steady(threes, 1.0 / 3.0, 0.0, 16.0, QUARTER);
				steady(run, 0.125, 0.0, 16.0, QUARTER);
				steady(eighths, 0.5, 0.0, 16.0, QUARTER);
				const double three = GaitEar::listen(threes.trail, 4.0, 8.0, QUARTER), fast = GaitEar::listen(run.trail, 4.0, 8.0, QUARTER), silent = GaitEar::listen(eighths.trail, 4.0, 40.0, QUARTER);
				GaitHold plain, twice;
				twice.turn(1.0);
				for (auto *one : {&plain, &twice})
				{
					one->turn(three);
					one->turn(fast);
					one->turn(GaitEar::UNCLEAR);
				}
				ok &= check(plain.gait() == 0 && twice.gait() == 1, "triplets, a run, a held note change nothing");
				twice.turn(silent);
				const int still = twice.gait();
				twice.turn(silent);
				ok &= check(silent == GaitEar::SILENT && still == 1 && twice.gait() == 0, "he stops: a bar later it is still there, then it goes");
			}
			return ok;
		}

		// What the two gaits make of a written bar.
		bool foldsTheRhythm()
		{
			bool ok = true;
			for (const SequencerGrid grid : {SequencerGrid{404, false, 2}, SequencerGrid{708, false, 2}, SequencerGrid{404, true, 1}})
			{
				WrittenSheet sheet;
				const int bar = grid.barSteps();
				for (int b = 0; b < grid.barCount(); ++b)
					for (const int at : {0, 4, 6, 10})
						sheet.add({static_cast<double>(b * bar + at), b * bar + at + 1.0, at % 4 == 0 ? 0 : 1, 60, 0.5f + 0.03f * static_cast<float>(at)});
				LivePlan plan;
				const LiveRhythm rhythm(grid, grid.count(), 0.125, SeededChance{7});
				rhythm.twice(sheet, plan);
				const auto sounds = [&](double at, int module) { return std::any_of(plan.begin(), plan.end(), [&](const LiveStroke &one) { return one.module == module && std::abs(one.at - at) < 1.0e-6; }) || std::any_of(sheet.begin(), sheet.end(), [&](const WrittenStroke &one) { return one.module == module && std::abs(one.at - at) < 1.0e-6; }); };
				bool whole = true, sorted = true, alone = true;
				for (const auto &one : sheet)
				{
					const double start = std::floor(one.at / bar) * bar;
					for (const double at : {start + 0.5 * (one.at - start), start + 0.5 * (one.at - start) + 0.5 * bar})
						whole &= sounds(at, one.module);
				}
				for (int i = 0; i < plan.count; ++i)
				{
					sorted &= i == 0 || plan[i - 1].at <= plan[i].at;
					alone &= plan[i].at < grid.count() && plan[i].force() < 1.0f && std::none_of(sheet.begin(), sheet.end(), [&](const WrittenStroke &one) { return one.module == plan[i].module && std::abs(one.at - plan[i].at) < 1.0e-6; });
				}
				std::printf("    %d/%d%s: %d written, %d more to go twice as fast\n", grid.numerator(), grid.denominator(), grid.triplets ? " in triplets" : "", sheet.count, plan.count);
				ok &= check(whole && sorted && alone, "twice in the time of one, and never a stroke on a written one");
				auto half = LiveRhythm::half(sheet, grid, 0);
				const auto other = LiveRhythm::half(sheet, grid, 1);
				const auto last = static_cast<std::size_t>((grid.barCount() - 1) * bar);
				ok &= check(!half.aside[0] && !half.aside[last] && !other.aside[last], "half as fast, the first beat stays");
				ok &= check(half.aside[4] && half.aside[last + 4] && other.aside[last + 6] && other.aside[last + 10], "what lies between is brushed, in every bar");
				half.start = 8.0;
				half.loop = grid.sceneQuarters();
				bool again = true;
				for (const int turn : {-1, 0, 1, 50})
					again &= half.recedes(8.0 + turn * half.loop + 4.0 * half.step) && !half.recedes(8.0 + turn * half.loop);
				half.loop = 0.0;
				ok &= check(again && !half.recedes(8.0 + grid.sceneQuarters() + 4.0 * half.step), "at each turn of the loop, and not on what comes after it");
			}
			{
				// Too fast for his hands: only what falls on a step.
				WrittenSheet sheet;
				for (int at = 0; at < 16; ++at)
					sheet.add({static_cast<double>(at), at + 1.0, 0, 60, 0.6f});
				LivePlan slow, fast;
				LiveRhythm({}, 16.0, 0.2, SeededChance{7}).twice(sheet, slow);
				LiveRhythm({}, 16.0, 0.09, SeededChance{7}).twice(sheet, fast);
				ok &= check(slow.count == 16 && fast.count == 0, "a rhythm that is full already is doubled only where hands can");
			}
			return ok;
		}

		// In a song: tablas with a sparse rhythm, a hand on the keys of another module.
		std::unique_ptr<FeelSong> tablas(float share, int modules = 1)
		{
			auto song = std::make_unique<FeelSong>("Tabla", 0.8f, modules, instrument::timing::LOOSE, share);
			for (int m = 0; m < modules; ++m)
				song->write(m, beats(38 - 2 * m, m));
			return song;
		}
		void playing(FeelSong &song, const Beats &beats_, double from, double to, float force = 0.8f)
		{
			for (double bar = from; bar < to; bar += 4.0)
				for (const auto &[at, strength] : beats_)
					song.hand.push_back({bar + at, 0.1, strength * force, 60});
		}
		int source(const FeelSong &song) { return song.feel->mirrors(0); }

		bool inASong()
		{
			bool ok = true;
			{
				// Whatever the host asks for at once, the same rhythm; and nothing is allocated.
				std::vector<std::vector<float>> played;
				for (const int block : {64, 1024})
				{
					auto song = tablas(0.5f);
					playing(*song, TRESILLO, 0.0, 16.0);
					played.push_back(song->play(24.0, block, true));
					ok &= check(source(*song) == FeelSong::HAND, "it plays with the hand");
					ok &= check(song->stage.allocations == 0, "without asking for memory");
				}
				double most = 0.0, apart = 0.0;
				for (std::size_t i = 0; i < played[0].size(); ++i)
				{
					most = std::max(most, std::abs(static_cast<double>(played[0][i])));
					apart = std::max(apart, std::abs(static_cast<double>(played[0][i]) - played[1][i]));
				}
				std::printf("    blocks of 64 and 1024: %.2e apart, at %.3f\n", apart, most);
				ok &= check(most > 0.01 && apart < 1.0e-3 * most, "blocks of 64 or 1024, the same");
			}
			{
				// A written track that repeats itself, then a hand over it.
				auto song = std::make_unique<FeelSong>("Tabla", 0.8f, 1, instrument::timing::LOOSE, 0.5f, 1);
				song->write(0, beats(38, 0.0));
				std::vector<PhraseNote> line;
				for (double bar = 0.0; bar < 8.0; bar += 4.0)
					for (const auto &[at, force] : TRESILLO)
						line.push_back(note(bar + at, 0.2, 60, 0.8f * force));
				song->write(1, line);
				song->play(16.0, 256);
				const int alone = source(*song);
				const Beats his{{0.0, 1.0f}, {0.5, 0.8f}, {1.75, 0.9f}, {2.25, 0.7f}, {3.5, 0.9f}};
				playing(*song, his, 16.0, 32.0);
				song->play(16.0, 256, false, 16.0);
				std::printf("    a written line leads as %d, then the hand as %d\n", alone, source(*song));
				ok &= check(alone == FeelMirror::HANDS + 1, "a written line that nobody plays over leads");
				ok &= check(source(*song) == FeelSong::HAND, "a hand comes before it");
			}
			{
				// The host loops two bars, or jumps to another one: the hand has not jumped.
				auto song = tablas(0.5f);
				playing(*song, TRESILLO, 0.0, 8.0);
				song->play(8.0, 256);
				const auto name = song->feel->figureIdentity(0);
				for (int turn = 0; turn < 3; ++turn)
					song->play(8.0, 256);
				ok &= check(source(*song) == FeelSong::HAND && song->feel->figureIdentity(0) == name, "a loop in the host: the figure is the same one, turn after turn");
				song->hand.clear();
				playing(*song, TRESILLO, 40.0, 48.0);
				song->play(8.0, 256, false, 40.0);
				ok &= check(source(*song) == FeelSong::HAND && song->feel->figureIdentity(0) == name, "a jump of ten bars does not lose it either");
			}
			{
				auto closed = tablas(0.0f);
				playing(*closed, TRESILLO, 0.0, 16.0);
				closed->play(16.0, 256);
				ok &= check(source(*closed) == FigureHold::NOBODY && !closed->feel->figure(0, 12.0, 0.25).any() && closed->feel->lean(0, 12.0) == 0.0, "the knob at zero: nothing of it is played");
			}
			{
				// Clear, the first beat is firmer; in a run, it keeps a firm pulse, and does not run after the hand.
				auto square = tablas(0.5f), run = tablas(0.5f);
				playing(*square, {{0.0, 0.8f}, {0.5, 0.7f}, {1.0, 0.8f}, {1.5, 0.7f}, {2.0, 0.8f}, {2.5, 0.7f}, {3.0, 0.8f}, {3.5, 0.7f}}, 0.0, 16.0);
				for (double at = 0.0; at < 16.0; at += 0.125)
					run->hand.push_back({at, 0.06, 0.7f, 60});
				square->play(15.9, 256);
				run->play(15.9, 256);
				const auto &a = *square->feel, &b = *run->feel;
				std::printf("    odds on the first beat: %.2f; a run: rolls %d, ornaments later by %.2f, square %.2f\n", a.lean(0, 16.0), b.letsRoll(0, b.pulse(0, 15.9)) ? 1 : 0, b.later(0, b.pulse(0, 15.9)), a.later(0, a.pulse(0, 15.9)));
				ok &= check(a.lean(0, 16.0) > 0.15 && std::abs(a.lean(0, 14.5)) < 0.1, "he plays square: the first beat is firmer, the rest as it was");
				ok &= check(b.lean(0, 16.0) > 0.15 && !b.letsRoll(0, b.pulse(0, 15.9)) && b.later(0, b.pulse(0, 15.9)) > 0.2 && a.later(0, a.pulse(0, 15.9)) < 0.05, "a very fast run: a firm pulse, no roll, fewer ornaments");
			}
			return ok;
		}
	}

	bool FeelMirrorTest::run()
	{
		bool ok = findsWhatComesBack();
		ok &= holdsOn();
		ok &= feelsThePulse();
		ok &= hearsHimStop();
		ok &= knowsItsEcho();
		ok &= feelsTheGait();
		ok &= foldsTheRhythm();
		return ok & inASong();
	}
}
