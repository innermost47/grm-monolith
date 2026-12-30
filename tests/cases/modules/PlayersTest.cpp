// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/modules/PlayersTest.h"
#include <cmath>
#include <cstdio>
#include <memory>
#include "core/feel/AttackField.h"
#include "core/drums/DrumConstants.hpp"
#include "core/drums/DrumKit.h"
#include "core/dice/MelodyDraw.h"
#include "core/modules/PlayerHands.h"
#include "core/modules/PlayerPairs.h"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		constexpr int DAYAN = 2, BAYAN = 3;

		bool check(bool passed, const char *what)
		{
			if (!passed)
				std::printf("    FAILED: %s\n", what);
			return passed;
		}

		bool ties()
		{
			Players all;
			bool ok = check(!all.shares(0) && all.handsOf(1) == 2u, "each has its own musician");
			all.join(DAYAN, BAYAN);
			ok &= check(all.together(DAYAN, BAYAN) && all.handsOf(DAYAN) == 0b1100u && !all.shares(0), "two are tied");
			all.join(0, 1);
			ok &= check(all.together(0, 1) && !all.together(1, 2), "the two others too, by another musician");
			auto other = all;
			other.join(1, DAYAN);
			ok &= check(other.handsOf(1) == 0b0110u && !other.shares(0) && !other.shares(BAYAN), "two hands, no more: a new partner takes the place of the old one, on both sides");
			all.leave(BAYAN);
			return ok & check(!all.shares(DAYAN) && all.together(0, 1) && all.who[BAYAN] == player::ALONE && all.who[DAYAN] == player::ALONE, "nobody stays tied alone");
		}

		bool finding()
		{
			const auto drum = [](int id) { return PlayerPairs::partOf(GEOM_MEMBRANE, ExciterStrike, id); };
			const auto shaker = PlayerPairs::partOf(GEOM_PLATE, ExciterShake, 0), sitar = PlayerPairs::partOf(GEOM_STRING, ExciterPluck, 0);
			const PlayerPairs::Parts none{}, one{sitar, shaker, drum(DrumTabla), {}}, pair{sitar, shaker, drum(DrumTabla), drum(DrumBayan)};
			auto ok = check(PlayerPairs::settled({}, none, one) == Players{}, "a dayan alone waits");
			const auto tied = PlayerPairs::settled({}, one, pair);
			ok &= check(tied.together(DAYAN, BAYAN), "it finds the bayan as soon as it is there");
			ok &= check(PlayerPairs::settled({}, none, pair).together(DAYAN, BAYAN), "or both at once");
			ok &= check(PlayerPairs::settled({}, pair, pair) == Players{}, "untied by hand, they stay so while neither changes");
			ok &= check(PlayerPairs::settled(tied, pair, one) == Players{}, "one of them replaced goes its own way");
			auto chosen = Players{};
			chosen.join(1, DAYAN);
			ok &= check(PlayerPairs::settled(chosen, one, {sitar, shaker, drum(DrumDjembe), {}}).together(1, DAYAN), "a tie that a hand made stays, from one percussion to another");
			ok &= check(PlayerPairs::settled(chosen, one, {sitar, sitar, drum(DrumTabla), {}}) == Players{}, "a shaker that becomes a sitar lets go");
			ok &= check(shaker.percussion && !sitar.percussion && !PlayerPairs::partOf(GEOM_STRING, ExciterStrike, 0).percussion && !PlayerPairs::partOf(GEOM_OPEN_TUBE, ExciterLips, 0).percussion &&
				PlayerPairs::partOf(GEOM_BAR, ExciterStrike, 0).percussion && !PlayerPairs::partOf(GEOM_OFF, ExciterStrike, 0).percussion, "struck or shaken, a hand can hold it; a string, a breath or nothing, no");
			// A project of before, or an automation, may ask for anything.
			const auto kept = PlayerPairs::allowed({{1, 1, 1, 1}}, pair);
			ok &= check(kept.together(DAYAN, BAYAN) && !kept.shares(0) && !kept.shares(1), "of four that were tied, the tablas stay together");
			ok &= check(PlayerPairs::allowed({{1, 0, 1, 0}}, pair) == Players{}, "a sitar and a dayan are two musicians");
			return ok & check(!PlayerPairs::settled(chosen, one, pair).shares(BAYAN), "a dayan that is taken is not taken away");
		}

		PlayerHead head(int drum, double width)
		{
			PlayerHead one{width, {}, {}};
			for (int k = 0; k < 12; ++k)
				if (const auto &stroke = drums::STROKE_TABLE[drum][k]; stroke.force > 0.0)
				{
					one.spots.push_back({DrumKit::keyOf(0) + k, stroke.pos});
					one.bols.push_back(PlayerHands::bolOf(stroke.name));
				}
			return one;
		}

		// A thousand bars of tabla: two hands, both of them on the strong strokes, the deep head under the light one.
		bool hands()
		{
			const std::vector<PlayerHead> heads{head(DrumTabla, 0.14), head(DrumBayan, 0.23)};
			const PlayerHands both(heads);
			const SequencerGrid grid{SequencerGrid::common, false, 2};
			int strokes = 0, together = 0, first = 0, matched = 0, deep = 0;
			constexpr int DRAWS = 500;
			for (unsigned seed = 0; seed < DRAWS; ++seed)
			{
				MelodyDraw drawing(grid, seed);
				const auto drawn = drawing.strokes(both.spots());
				const auto dayan = both.partOf(0, drawn), bayan = both.partOf(1, drawn);
				for (std::size_t i = 0; i < drawn.size(); ++i)
				{
					strokes += dayan[i].gate || bayan[i].gate ? 1 : 0;
					deep += bayan[i].gate ? 1 : 0;
					if (!dayan[i].gate || !bayan[i].gate)
						continue;
					++together;
					first += i == 0 ? 1 : 0;
					const auto bol = [](int drum, int key) { return PlayerHands::bolOf(drums::STROKE_TABLE[drum][key - DrumKit::keyOf(0)].name); };
					matched += !bol(DrumTabla, dayan[i].note).empty() && bol(DrumTabla, dayan[i].note) == bol(DrumBayan, bayan[i].note) ? 1 : 0;
				}
			}
			std::printf("    tabla: %.1f strokes a bar, %.0f %% with both hands, the bayan in %.0f %%, both on the first beat %.0f %% of the time\n", strokes / (2.0 * DRAWS), 100.0 * together / strokes, 100.0 * deep / strokes, 100.0 * first / DRAWS);
			bool ok = check(together > strokes / 10 && together < strokes / 2, "some strokes take both hands, not all");
			ok &= check(matched == together, "and they are those that go together: Dha is Na with Ge");
			ok &= check(first > DRAWS / 2, "the first beat mostly takes both");
			ok &= check(deep > strokes / 4 && deep < 3 * strokes / 4, "the two heads share the rhythm");

			// Drums that have no such names, and a third one.
			const PlayerHands three({head(DrumDjembe, 0.32), head(DrumDarbouka, 0.22), head(DrumDaf, 0.5)});
			int most = 0, both3 = 0;
			for (unsigned seed = 0; seed < DRAWS; ++seed)
			{
				MelodyDraw drawing(grid, seed);
				drawing.feel(1.0);
				const auto drawn = drawing.strokes(three.spots());
				std::array<std::vector<DrawnStep>, 3> parts{three.partOf(0, drawn), three.partOf(1, drawn), three.partOf(2, drawn)};
				for (std::size_t i = 0; i < drawn.size(); ++i)
				{
					const int at = parts[0][i].gate + parts[1][i].gate + parts[2][i].gate;
					most = std::max(most, at);
					both3 += at == 2 ? 1 : 0;
				}
			}
			ok &= check(most == 2 && both3 > 0, "three drums, and never more than two hands");
			const std::vector<int> busy(static_cast<std::size_t>(grid.count()), 2);
			MelodyDraw drawing(grid, 1);
			const auto held = both.partOf(0, drawing.strokes(both.spots()), busy);
			return ok & check(std::none_of(held.begin(), held.end(), [](const DrawnStep &s) { return s.gate; }), "hands that are elsewhere strike nothing");
		}

		bool loops()
		{
			const SequencerGrid two{SequencerGrid::common, false, 2}, one{SequencerGrid::common, false, 1}, triplets{SequencerGrid::common, true, 1};
			std::vector<DrawnStep> steps(static_cast<std::size_t>(two.count()));
			steps[0].gate = steps[4].gate = steps[20].gate = true;
			const auto shorter = PlayerHands::onto(one, steps, two), other = PlayerHands::onto(triplets, steps, two);
			const auto struck = [](const std::vector<DrawnStep> &some) { return std::count_if(some.begin(), some.end(), [](const DrawnStep &s) { return s.gate; }); };
			bool ok = check(static_cast<int>(shorter.size()) == one.count() && shorter[0].gate && shorter[4].gate && struck(shorter) == 2, "a shorter loop takes what fits in it");
			return ok & check(static_cast<int>(other.size()) == triplets.count() && struck(other) == 2 && other[static_cast<std::size_t>(std::lround(1.0 / triplets.quarters()))].gate, "another division keeps the moments");
		}

		// Two tracks of one musician, a third that follows alone.
		bool energy()
		{
			AttackField field;
			TransportState transport;
			transport.playing = true;
			for (const int t : {DAYAN, BAYAN})
				field.share(t, 0b1100u);
			field.begin(transport, DEFAULT_SAMPLE_RATE);
			const auto play = [&](int track, float force, int strokes)
			{
				for (int i = 0; i < strokes; ++i)
				{
					field.touch(60, force, 1u << track, true);
					field.advance(static_cast<int>(0.2 * DEFAULT_SAMPLE_RATE));
					field.touch(60, 0.0f, 1u << track, true);
					field.advance(static_cast<int>(0.13 * DEFAULT_SAMPLE_RATE));
				}
			};
			play(DAYAN, 0.95f, 24);
			bool ok = check(std::abs(field.lift(BAYAN)) < 1e-9 && std::abs(field.lift(DAYAN)) < 1e-9 && field.lift(1) > 0.2, "a musician does not follow his own other hand, the others do");
			ok &= check(!field.present(BAYAN) && field.present(1), "nor answers it");
			play(0, 0.95f, 24);
			ok &= check(field.lift(BAYAN) > 0.2 && field.lift(BAYAN) == field.lift(DAYAN), "somebody else carries both, by the same energy");
			for (const int t : {DAYAN, BAYAN})
				field.share(t, 1u << t);
			play(DAYAN, 0.95f, 24);
			return ok & check(field.lift(BAYAN) != field.lift(DAYAN), "untied while it plays, each follows the other again");
		}
	}

	bool PlayersTest::run()
	{
		bool ok = ties();
		ok &= finding();
		ok &= hands();
		ok &= loops();
		return ok & energy();
	}
}
