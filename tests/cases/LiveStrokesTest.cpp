// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/LiveStrokesTest.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <memory>
#include <set>
#include <string>
#include <vector>
#include "core/AttackField.h"
#include "core/HeadSpots.h"
#include "core/LiveConstants.hpp"
#include "core/LiveRhythm.h"
#include "core/LiveStrokes.h"
#include "core/MusicalScales.h"
#include "core/ParameterRegistry.h"
#include "support/AllocationTracker.h"
#include "support/PhraseStage.h"
#include "support/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		constexpr unsigned IDEAS = 300;
		constexpr int WIDE = 1, NARROW = 0;

		bool check(bool ok, const char *what)
		{
			std::printf("    [%s] %s\n", ok ? "ok" : "FAIL", what);
			return ok;
		}

		bool offTheSteps(double at) { return std::abs(at - std::round(at)) > 0.01; }

		// A song with Feel on a preset: its first modules play a written roll each.
		struct Song
		{
			PhraseStage stage;
			std::unique_ptr<AttackField> feel = std::make_unique<AttackField>();
			std::unique_ptr<LiveStrokes> live;

			Song(const char *preset, float middle, int modules)
				: stage(preset, false, [=](Settings &settings)
						{
							for (int m = 0; m < NUM_MODULES; ++m)
							{
								const std::string prefix(ParameterRegistry::modulePrefix(m));
								settings.values.at(prefix + SEQ_ROUTE_ID) = m < modules ? 1.0f : 0.0f;
								settings.values.at(prefix + "feel") = m < modules ? 1.0f : 0.0f;
								settings.values.at(prefix + "feel_middle") = middle;
								settings.values.at(prefix + "feel_max") = std::max(middle, 0.9f);
							}
						})
			{
				live = std::make_unique<LiveStrokes>(*stage.data, stage.cue, stage.player);
				stage.engine->listen(*feel, stage.data.get());
			}
			void write(int track, std::vector<PhraseNote> notes)
			{
				Phrase phrase;
				phrase.enabled = true;
				phrase.length = phrase.loopEnd = 8.0;
				phrase.notes = std::move(notes);
				stage.data->phrases.set({0, track, 0}, phrase);
			}
			std::vector<float> play(double quarters, int block, bool counting = false)
			{
				const int total = static_cast<int>(std::lround(quarters * PhraseStage::QUARTER_SAMPLES));
				std::vector<float> left(static_cast<std::size_t>(total)), right(left);
				TransportState transport;
				transport.playing = true;
				transport.bpm = PhraseStage::BPM;
				if (counting)
					AllocationTracker::begin();
				for (int at = 0; at < total; at += block)
				{
					transport.ppq = at / PhraseStage::QUARTER_SAMPLES;
					OutputBuses buses;
					buses.mainLeft = left.data() + at;
					buses.mainRight = right.data() + at;
					stage.engine->beginBlock(transport);
					live->render(*stage.engine, buses, transport, DEFAULT_SAMPLE_RATE, 0, std::min(block, total - at));
					stage.engine->endBlock();
				}
				if (counting)
					stage.allocations = AllocationTracker::end();
				return left;
			}
		};

		PhraseNote note(double start, double length, int key, float velocity)
		{
			PhraseNote one;
			one.start = start;
			one.length = length;
			one.note = key;
			one.velocity = velocity;
			return one;
		}
		std::vector<PhraseNote> beats(int key, double from)
		{
			std::vector<PhraseNote> all;
			for (double at = from; at < 8.0; at += 2.0)
				all.push_back(note(at, 0.25, key, 0.6f));
			return all;
		}

		// The spots of its heads as LiveStrokes gives them: the wide one first.
		std::vector<StrokeSpot> spotsOf(const char *preset, int heads)
		{
			const PhraseStage stage(preset);
			std::vector<StrokeSpot> all;
			for (int m = 0; m < heads; ++m)
			{
				std::vector<StrokeSpot> some(DRUM_PADS);
				some.resize(static_cast<std::size_t>(HeadSpots::of(stage.engine->body(m), some.data())));
				for (const auto &one : some)
					all.push_back({LiveRhythm::spotKey(m, one.key), ((heads == 2 && m == NARROW ? 1 : 0) + one.landing) / heads, one.ring});
			}
			return all;
		}

		WrittenSheet halves(const SequencerGrid &grid, int first, int second)
		{
			WrittenSheet written;
			const int beat = std::max(1, grid.division());
			for (int at = 0, i = 0; at < grid.count(); at += 2 * beat, ++i)
				written.add({static_cast<double>(at), at + 1.0, (i % 2 == 0 ? first : second) / MIDI_KEY_COUNT, (i % 2 == 0 ? first : second) % MIDI_KEY_COUNT, 0.6f});
			return written;
		}

		// As far apart as those that a score gives.
		std::uint64_t seedOf(unsigned idea) { return (0xCBF29CE484222325ull ^ idea) * 0x100000001B3ull; }

		std::unique_ptr<LivePlan> planned(const SequencerGrid &grid, const std::vector<StrokeSpot> &spots, const WrittenSheet &written, unsigned seed, double seconds)
		{
			auto plan = std::make_unique<LivePlan>();
			LiveRhythm(grid, grid.count(), seconds, SeededChance{seedOf(seed)}).drums(written, spots.data(), static_cast<int>(spots.size()), *plan);
			return plan;
		}

		bool bothHands()
		{
			const SequencerGrid grid{SequencerGrid::common, false, 2};
			const auto spots = spotsOf("Tabla", 2);
			const auto written = halves(grid, LiveRhythm::spotKey(WIDE, 36), LiveRhythm::spotKey(NARROW, 38));
			int wide = 0, threes = 0, plain = 0;
			double usual = 0.0, full = 0.0, fromWide = 0.0;
			bool free = true;
			for (unsigned seed = 0; seed < IDEAS; ++seed)
			{
				const auto plan = planned(grid, spots, written, seed, 0.125);
				int here = 0, off = 0;
				std::set<int> kinds;
				for (const auto &one : *plan)
				{
					here += one.module == WIDE ? 1 : 0;
					kinds.insert(LiveRhythm::spotKey(one.module, one.key));
					off += offTheSteps(one.at) ? 1 : 0;
					usual += one.rank <= live::REACH_FROM + 0.5 * live::REACH_SPAN ? 1.0 : 0.0;
					full += one.rank <= live::REACH_FROM + live::REACH_SPAN ? 1.0 : 0.0;
					free &= std::none_of(written.begin(), written.end(), [&](const WrittenStroke &w) { return std::abs(w.at - one.at) < 0.3; });
				}
				wide += here > 0 ? 1 : 0;
				plain += kinds.size() < 2 ? 1 : 0;
				threes += off > 0 ? 1 : 0;
				fromWide += static_cast<double>(here) / std::max(1, plan->count);
			}
			std::printf("    %zu spots; round 2 strokes a bar: %.1f halfway, %.1f at the fullest; the wide head fills in %.0f %% of the ideas, %.0f %% of the strokes; three for two in %.0f %%; one kind of stroke in %.0f %%\n",
				spots.size(), usual / (2.0 * IDEAS), full / (2.0 * IDEAS), 100.0 * wide / IDEAS, 100.0 * fromWide / IDEAS, 100.0 * threes / IDEAS, 100.0 * plain / IDEAS);
			bool ok = check(free, "between the written strokes, never on them");
			ok &= check(wide > static_cast<int>(IDEAS) / 3 && wide < static_cast<int>(IDEAS), "the two hands fill, not always the same way");
			ok &= check(plain < static_cast<int>(IDEAS) / 20, "several strokes of the drum answer each other");
			ok &= check(threes > static_cast<int>(IDEAS) / 6, "three for two now and then");
			return ok & check(usual / (2.0 * IDEAS) >= 1.5 && full > 1.5 * usual, "a few at once, a roll of the hands at the fullest");
		}

		bool everyMeter()
		{
			const auto spots = spotsOf("Daf", 1);
			bool inside = true, order = true;
			int meters = 0;
			for (int meter = 100; meter < 1700; ++meter)
				for (const bool triplets : {false, true})
				{
					if (!SequencerGrid::valid(meter) || SequencerGrid{meter, triplets, 1}.barSteps() > SEQ_BAR_CAPACITY)
						continue;
					SequencerGrid grid{meter, triplets, 1};
					grid.bars = std::min(2, grid.mostBars());
					++meters;
					const auto plan = planned(grid, spots, halves(grid, 36, 38), static_cast<unsigned>(meter), 0.12);
					double before = -1.0;
					for (const auto &one : *plan)
					{
						inside &= one.at >= 0.0 && one.at < grid.count() && one.until > one.at;
						order &= one.at >= before;
						before = one.at;
					}
				}
			std::printf("    %d meters\n", meters);
			return check(meters > 20 && inside && order, "every meter has its own, inside its bars, in order");
		}

		// Middle carries the strokes: no hand is needed.
		bool onTheAudioThread()
		{
			const auto hear = [](int block, bool counting, std::size_t &allocations, int &added)
			{
				Song song("Tabla", 0.85f, 2);
				song.write(NARROW, beats(38, 1.0));
				song.write(WIDE, beats(36, 0.0));
				auto heard = song.play(16.0, block, counting);
				allocations = song.stage.allocations;
				added = song.live->latest(NARROW).count + song.live->latest(WIDE).count;
				return heard;
			};
			std::size_t allocations = 0, none = 0;
			int added = 0, same = 0;
			const auto small = hear(64, true, allocations, added), large = hear(1024, false, none, same);
			double apart = 0.0, loud = 0.0;
			for (std::size_t i = 0; i < small.size(); ++i)
			{
				apart = std::max<double>(apart, std::abs(small[i] - large[i]));
				loud = std::max<double>(loud, std::abs(small[i]));
			}
			std::printf("    %d and %d strokes added; blocks of 64 and 1024: %.2g apart for a peak of %.2f; %zu allocations\n", added, same, apart, loud, allocations);
			bool ok = check(added > 4, "a middle set high adds strokes by itself");
			ok &= check(allocations == 0, "without a single allocation on the audio thread");
			return ok & check(same == added && loud > 0.01 && apart < 1.0e-5, "the same sound whatever the size of the blocks, past the end of the loop too");
		}

		// A frame drum, and a shaker that has one sound: few strokes written, the hand grows, and the rhythm is no longer bare.
		bool fillsWhatIsBare()
		{
			bool ok = true;
			for (const char *preset : {"Daf", "Ghungroo", "Manjira"})
			{
				std::array<double, 5> strokes{};
				const std::array<float, 5> middles{0.5f, 0.58f, 0.65f, 0.75f, 0.9f};
				for (std::size_t i = 0; i < middles.size(); ++i)
				{
					Song song(preset, middles[i], 1);
					song.write(0, beats(38, 0.0));
					song.play(8.0, 256);
					strokes[i] = song.live->latest(0).count / 2.0;
				}
				std::printf("    %s, 2 strokes a bar: %.1f added at rest, then %.1f, %.1f, %.1f, %.1f\n", preset, strokes[0], strokes[1], strokes[2], strokes[3], strokes[4]);
				ok &= strokes[0] == 0.0 && std::is_sorted(strokes.begin(), strokes.end()) && strokes[2] >= 1.0 && strokes[4] >= 6.0;
			}
			return check(ok, "a drum and a shaker with little written are filled as the energy grows, and left as written at rest");
		}

		// Held from end to end, a drone leaves no silence to fill; an empty roll has nothing to go round.
		bool leavesAlone()
		{
			Song song("Sitar", 0.85f, 1);
			song.write(0, {note(0.0, 8.0, 50, 0.6f)});
			song.play(8.0, 256);
			bool ok = check(song.live->latest(0).count == 0, "a held note gets nothing");
			ok &= check(song.stage.data->trackGrid(PatternId{}) == SequencerGrid{}, "no pattern at all has the usual bar");
			song.write(0, {});
			song.play(8.0, 256);
			return ok & check(song.live->latest(0).count == 0, "an empty roll stays empty");
		}
	}

	bool LiveStrokesTest::run()
	{
		bool ok = bothHands();
		ok &= everyMeter();
		ok &= onTheAudioThread();
		ok &= fillsWhatIsBare();
		return ok & leavesAlone();
	}
}
