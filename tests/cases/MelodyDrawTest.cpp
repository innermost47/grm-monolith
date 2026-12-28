// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/MelodyDrawTest.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <memory>
#include <set>
#include "core/DiceConstants.hpp"
#include "core/HeardSteps.h"
#include "core/MelodyConstants.hpp"
#include "core/MelodyDraw.h"
#include "core/MusicalScales.h"
#include "models/SequencerData.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		constexpr unsigned DRAWS = 400;
		constexpr int CENTRE = 67;

		bool check(bool ok, const char *what)
		{
			std::printf("    [%s] %s\n", ok ? "ok" : "FAIL", what);
			return ok;
		}

		const MusicalScale &scale(const char *name) { return MusicalScales::all()[static_cast<std::size_t>(MusicalScales::find(name))]; }

		std::vector<int> notesOf(const std::vector<DrawnStep> &steps)
		{
			std::vector<int> notes;
			for (const auto &step : steps)
				if (step.gate)
					notes.push_back(step.note);
			return notes;
		}

		bool scalesAreKnown()
		{
			const auto &all = MusicalScales::all();
			std::set<std::string> names;
			bool rooted = true, short_ = true;
			for (const auto &one : all)
			{
				names.insert(one.name);
				rooted &= one.has(0) && one.count() >= 5;
				short_ &= one.shortName.size() <= 12;
			}
			bool ok = check(names.size() == all.size() && rooted && short_, "each scale has its own name, its root, five notes at least");
			ok &= check(scale("Dorian").notes == 0x6ADu && scale("Lydian").has(6) && scale("Phrygian dominant").has(1) && scale("Phrygian dominant").has(4) && scale("Minor pentatonic").notes == 0x4A9u, "the modes start from their own note");
			return ok & check(all[static_cast<std::size_t>(MusicalScales::usual())].name == "Minor pentatonic" && MusicalScales::find("no such scale") == MusicalScales::usual(), "an unknown one is the usual one");
		}

		bool everyKeyAndMeter()
		{
			bool inside = true, homes = true, first = true, reach = true;
			unsigned seed = 1;
			for (const auto &one : MusicalScales::all())
				for (int root = 0; root < OCTAVE_SEMITONES; ++root)
				{
					const auto notes = notesOf(MelodyDraw({SequencerGrid::common, false, 1 + root % 4}, ++seed).melody(one, root, 60, 55));
					for (const int note : notes)
					{
						inside &= one.has(note - root);
						reach &= note >= 55 && note <= SEQ_NOTE_MAX;
					}
					homes &= !notes.empty() && (notes.back() - root) % OCTAVE_SEMITONES == 0;
				}
			for (int meter = 100; meter < 1700; ++meter)
				for (const bool triplets : {false, true})
				{
					SequencerGrid grid{meter, triplets, 1};
					if (!SequencerGrid::valid(meter) || grid.count() > SEQ_CAPACITY)
						continue;
					for (const int bars : {1, 3})
					{
						grid.bars = std::min(bars, grid.mostBars());
						const auto steps = MelodyDraw(grid, ++seed).melody(scale("Dorian"), 2, CENTRE);
						first &= static_cast<int>(steps.size()) == grid.count() && steps.front().gate;
					}
				}
			bool ok = check(inside && reach, "every note is in the scale, for every scale and every root, above the lowest that is allowed");
			ok &= check(homes, "the last one is the root");
			return ok & check(first, "every meter has its melody, from its first step");
		}

		bool goesLikeAMelody()
		{
			int small = 0, leaps = 0, wide = 0, forbidden = 0, repeats = 0, far = 0, total = 0, byStep = 0, gated[melody::LEVELS]{}, slides = 0, badSlides = 0;
			double sum = 0.0;
			const SequencerGrid grid{SequencerGrid::common, false, 4};
			for (unsigned seed = 0; seed < DRAWS; ++seed)
			{
				const auto steps = MelodyDraw(grid, seed).melody(scale("Major (Ionian)"), 0, CENTRE);
				const auto notes = notesOf(steps);
				for (std::size_t i = 0; i < notes.size(); ++i)
				{
					++total;
					sum += notes[i];
					far += std::abs(notes[i] - CENTRE) > OCTAVE_SEMITONES ? 1 : 0;
					if (i == 0)
						continue;
					const int leap = std::abs(notes[i] - notes[i - 1]);
					++leaps;
					small += leap <= 2 ? 1 : 0;
					wide += leap > 5 ? 1 : 0;
					repeats += i >= 3 && notes[i] == notes[i - 1] && notes[i] == notes[i - 2] && notes[i] == notes[i - 3] ? 1 : 0;
				}
				byStep += notes.size() > 1 && std::abs(notes.back() - notes[notes.size() - 2]) <= 2 ? 1 : 0;
				for (int i = 0; i < grid.count(); ++i)
				{
					const auto &one = steps[static_cast<std::size_t>(i)];
					gated[i % 16 == 0 ? 0 : i % 4 == 0 ? 1 : i % 2 == 0 ? 2 : 3] += one.gate ? 1 : 0;
					if (!one.slide)
						continue;
					++slides;
					badSlides += i + 1 < grid.count() && steps[static_cast<std::size_t>(i) + 1].gate && std::abs(steps[static_cast<std::size_t>(i) + 1].note - one.note) <= melody::SLIDE_REACH ? 0 : 1;
				}
				for (std::size_t i = 1; i < steps.size(); ++i)
					forbidden += steps[i].velocity <= 0.0f || steps[i].velocity > 1.0f ? 1 : 0;
			}
			const double bars = 4.0 * DRAWS;
			std::printf("    %.0f %% of small steps, %.1f %% wider than a fourth, centre %.1f, %.1f %% beyond an octave; notes on the bar %.2f, a beat %.2f, a half %.2f, the rest %.2f\n", 100.0 * small / leaps, 100.0 * wide / leaps,
				sum / total, 100.0 * far / total, gated[0] / bars, gated[1] / (3 * bars), gated[2] / (4 * bars), gated[3] / (8 * bars));
			bool ok = check(2 * small > leaps && wide * 10 < leaps, "more than half of its intervals are of two semitones or less, as in the songs the model was measured on");
			ok &= check(std::abs(sum / total - CENTRE) < 2.0 && far * 50 < total, "it stays round its centre");
			ok &= check(byStep == static_cast<int>(DRAWS), "it comes home by the note beside");
			ok &= check(repeats * 200 < leaps && forbidden == 0, "it does not insist on one note");
			ok &= check(gated[0] / bars > gated[1] / (3 * bars) && gated[1] / 3 > gated[2] / 4 && gated[1] / 3 > gated[3] / 8, "the bar and the beats have more notes than what lies between them");
			return ok & check(slides > 0 && badSlides == 0, "it slides to the next step only, and never far");
		}

		bool tellsItsMode()
		{
			// The share of the note that makes a mode: Dorian has its major sixth, Aeolian its minor one, Lydian its sharp fourth.
			const auto share = [](const char *name, int semitones)
			{
				int found = 0, total = 0;
				for (unsigned seed = 0; seed < DRAWS; ++seed)
					for (const int note : notesOf(MelodyDraw({SequencerGrid::common, false, 2}, seed).melody(scale(name), 0, 65)))
					{
						++total;
						found += note % OCTAVE_SEMITONES == semitones ? 1 : 0;
					}
				return static_cast<double>(found) / total;
			};
			const double lydian = share("Lydian", 6), phrygian = share("Phrygian", 1), dorian = share("Dorian", 9), root = share("Phrygian", 0);
			std::printf("    Lydian fourth %.1f %%, Phrygian second %.1f %%, Dorian sixth %.1f %%, root %.1f %%\n", 100.0 * lydian, 100.0 * phrygian, 100.0 * dorian, 100.0 * root);
			return check(lydian > 0.04 && phrygian > 0.04 && dorian > 0.015 && root > phrygian, "the note that makes a mode is heard, and its root more than it");
		}

		bool answersItself()
		{
			int same = 0, compared = 0;
			bool back = true, repeatable = true;
			for (unsigned seed = 0; seed < DRAWS; ++seed)
			{
				const auto steps = MelodyDraw({SequencerGrid::common, false, 4}, seed).melody(scale("Dorian"), 2, CENTRE);
				for (std::size_t i = 0; i < 16; ++i)
				{
					same += steps[i].gate == steps[i + 16].gate ? 1 : 0;
					++compared;
					back &= steps[i].gate == steps[i + 32].gate && (i >= 8 || !steps[i].gate || steps[i].note == steps[i + 32].note);
				}
				const auto again = MelodyDraw({SequencerGrid::common, false, 4}, seed).melody(scale("Dorian"), 2, CENTRE);
				for (std::size_t i = 0; i < steps.size(); ++i)
					repeatable &= steps[i].gate == again[i].gate && steps[i].note == again[i].note;
			}
			bool ok = check(back, "its opening comes back in the third bar");
			ok &= check(same * 10 > compared * 8 && same < compared, "the answer has the rhythm of the question, not quite the same");
			return ok & check(repeatable, "one seed gives one melody");
		}

		bool rhythmsAreKnown()
		{
			const auto turned = [](std::vector<bool> rhythm, const std::vector<int> &wanted)
			{
				for (std::size_t turn = 0; turn < rhythm.size(); ++turn)
				{
					std::vector<int> places;
					for (std::size_t i = 0; i < rhythm.size(); ++i)
						if (rhythm[i])
							places.push_back(static_cast<int>(i));
					if (places == wanted)
						return true;
					std::rotate(rhythm.begin(), rhythm.begin() + 1, rhythm.end());
				}
				return false;
			};
			std::set<std::vector<bool>> drawn;
			for (unsigned seed = 0; seed < DRAWS; ++seed)
			{
				std::vector<bool> rhythm;
				for (const auto &one : MelodyDraw({}, seed).melody(scale("Dorian"), 0, CENTRE))
					rhythm.push_back(one.gate);
				drawn.insert(rhythm);
			}
			std::printf("    %d rhythms of one bar in %u draws\n", static_cast<int>(drawn.size()), DRAWS);
			return check(turned(MelodyDraw::spread(3, 8), {0, 3, 6}) && turned(MelodyDraw::spread(5, 8), {0, 2, 3, 5, 6}) && turned(MelodyDraw::spread(5, 16), {0, 3, 6, 9, 12}) && turned(MelodyDraw::spread(7, 16), {0, 3, 5, 7, 10, 12, 14}),
				"the tresillo, the cinquillo, the bossa nova and the samba come out of one rule") & check(drawn.size() > DRAWS / 3, "two draws seldom have the same rhythm");
		}

		bool keepsWhatItIsAsked()
		{
			bool notesStay = true, rhythmStays = true;
			int moved = 0, others = 0;
			const SequencerGrid grid{SequencerGrid::common, false, 2};
			for (unsigned seed = 0; seed < DRAWS; ++seed)
			{
				const auto first = MelodyDraw(grid, seed).melody(scale("Dorian"), 2, CENTRE);
				MelodyDraw rhythm(grid, seed + DRAWS), notes(grid, seed + DRAWS);
				rhythm.keep(first, DrawRhythm);
				notes.keep(first, DrawPitches);
				const auto beaten = rhythm.melody(scale("Dorian"), 2, CENTRE), sung = notes.melody(scale("Dorian"), 2, CENTRE);
				for (std::size_t i = 0; i < first.size(); ++i)
				{
					notesStay &= beaten[i].note == first[i].note;
					moved += beaten[i].gate != first[i].gate ? 1 : 0;
					rhythmStays &= sung[i].gate == first[i].gate && sung[i].hold == first[i].hold && sung[i].velocity == first[i].velocity;
					others += sung[i].gate && sung[i].note != first[i].note ? 1 : 0;
				}
			}
			bool ok = check(notesStay && moved > static_cast<int>(DRAWS), "another rhythm on the same notes");
			return ok & check(rhythmStays && others > static_cast<int>(DRAWS), "other notes on the same rhythm");
		}

		bool listensToAnother()
		{
			auto data = std::make_unique<SequencerData>();
			const SequencerGrid grid{SequencerGrid::common, false, 2};
			auto &steps = data->steps(1);
			for (auto &step : steps)
				step.gate.store(false);
			for (const int i : {0, 3, 6, 8, 11, 14}) // one bar, which comes round again
			{
				steps[static_cast<std::size_t>(i)].gate.store(true);
				steps[static_cast<std::size_t>(i)].note.store(i < 8 ? 60 : 67);
			}
			const auto heard = HeardSteps::of(*data, data->shown(1), grid);
			bool ok = check(heard.size() == 32 && heard[3].struck && heard[19].struck && !heard[1].struck && heard[1].notes == 1u && heard[24].notes == 1u << 7, "it hears the strokes and the notes of the other, over its own bars");
			int over[2]{}, played[2]{}, grating[2]{}, strong[2]{};
			for (unsigned seed = 0; seed < DRAWS; ++seed)
				for (const auto how : {DrawAnswers, DrawAlong})
				{
					MelodyDraw draw(grid, seed);
					draw.listen(heard, how);
					const auto drawn = draw.melody(scale("Major (Ionian)"), 0, CENTRE);
					for (std::size_t i = 0; i < drawn.size(); ++i)
					{
						played[how] += drawn[i].gate ? 1 : 0;
						over[how] += drawn[i].gate && heard[i].struck ? 1 : 0;
					}
				}
			// Alone, then beside it, on the beats of one rhythm.
			std::vector<DrawnStep> beats(32);
			for (std::size_t i = 0; i < beats.size(); i += 4)
				beats[i].gate = true;
			for (unsigned seed = 0; seed < DRAWS; ++seed)
				for (const int beside : {0, 1})
				{
					MelodyDraw draw(grid, seed);
					draw.keep(beats, DrawPitches);
					if (beside != 0)
						draw.listen(heard, DrawAlong);
					const auto drawn = draw.melody(scale("Major (Ionian)"), 0, CENTRE);
					for (std::size_t i = 0; i < drawn.size(); i += 4)
						for (int pc = 0; pc < OCTAVE_SEMITONES; ++pc)
							if ((heard[i].notes >> pc & 1u) != 0)
							{
								const int apart = (drawn[i].note - pc) % OCTAVE_SEMITONES, interval = std::min(apart, OCTAVE_SEMITONES - apart);
								++strong[beside];
								grating[beside] += interval == 1 || interval == 2 || interval == melody::TRITONE ? 1 : 0;
							}
				}
			std::printf("    on its strokes: %.0f %% answering, %.0f %% along; dissonant beats: %.0f %% alone, %.0f %% beside it\n", 100.0 * over[DrawAnswers] / played[DrawAnswers], 100.0 * over[DrawAlong] / played[DrawAlong],
				100.0 * grating[0] / strong[0], 100.0 * grating[1] / strong[1]);
			ok &= check(over[DrawAnswers] * 6 < played[DrawAnswers], "answering, it plays in its silences");
			ok &= check(over[DrawAlong] * 10 > played[DrawAlong] * 6, "along, on its strokes");
			ok &= check(grating[1] * 2 < grating[0], "its notes agree with those that ring");

			// A phrase is heard as well, its notes a little off the steps.
			Phrase phrase;
			phrase.enabled = true;
			phrase.length = phrase.loopEnd = 4.0;
			phrase.notes = {{0.03, 1.5, 62, 0.8f}, {1.97, 0.5, 69, 0.8f}};
			data->phrases.set(data->shown(2), phrase);
			const auto sung = HeardSteps::of(*data, data->shown(2), grid);
			return ok & check(sung[0].struck && sung[8].struck && sung[16].struck && !sung[4].struck && sung[4].notes == 1u << 2 && sung[8].notes == 1u << 9 && sung[12].notes == 0u, "a phrase is heard too, round its loop");
		}

		bool drumsAreStruck()
		{
			const std::vector<StrokeSpot> spots{{36, 0.8}, {37, 0.05}, {38, 0.5}, {39, 0.95}};
			double bar = 0.0, light = 0.0;
			int bars = 0, lights = 0;
			bool own = true, groove = true;
			for (unsigned seed = 0; seed < DRAWS; ++seed)
			{
				const auto steps = MelodyDraw({SequencerGrid::common, false, 4}, seed).strokes(spots);
				for (std::size_t i = 0; i < steps.size(); ++i)
				{
					if (!steps[i].gate)
						continue;
					const auto spot = std::find_if(spots.begin(), spots.end(), [&](const StrokeSpot &one) { return one.key == steps[i].note; });
					own &= spot != spots.end();
					if (spot == spots.end())
						continue;
					if (i % 16 == 0)
						bar += spot->landing;
					else if (i % 2 == 1)
						light += spot->landing;
					bars += i % 16 == 0 ? 1 : 0;
					lights += i % 2 == 1 ? 1 : 0;
				}
				for (std::size_t i = 0; i < 16; ++i)
					groove &= steps[i].gate == steps[i + 32].gate && (!steps[i].gate || steps[i].note == steps[i + 32].note);
			}
			bool ok = check(own, "a drum plays its own strokes and nothing else");
			ok &= check(bar / bars < 0.35 && light / lights > 0.6, "the deepest on the bar, the lightest between the beats");
			ok &= check(groove, "its groove comes back");
			const auto none = MelodyDraw({}, 1).strokes({});
			return ok & check(none.size() == 16 && notesOf(none).empty(), "one with no stroke stays silent");
		}

		const std::vector<StrokeSpot> STROKES{{36, 0.05}, {37, 0.4}, {38, 0.7}, {39, 0.95}};

		struct Portrait
		{
			double notes = 0.0, force = 0.0, height = 0.0, ends = 0.0; // of a bar; the mean of its notes; the share of the deepest and the lightest strokes
		};

		template <class Draw>
		Portrait portraitOf(double intensity, Draw draw)
		{
			Portrait all;
			double count = 0.0;
			for (unsigned seed = 0; seed < DRAWS; ++seed)
			{
				MelodyDraw drawing({SequencerGrid::common, false, 2}, seed);
				drawing.feel(intensity);
				for (const auto &one : draw(drawing))
					if (one.gate)
					{
						++count;
						all.force += one.velocity;
						all.height += one.note;
						all.ends += one.note == STROKES.front().key || one.note == STROKES.back().key ? 1.0 : 0.0;
					}
			}
			return {count / (2.0 * DRAWS), all.force / count, all.height / count, all.ends / count};
		}

		bool growsWithItsIntensity()
		{
			bool ok = true;
			for (const bool drum : {false, true})
			{
				std::array<Portrait, 5> at;
				for (std::size_t i = 0; i < at.size(); ++i)
					at[i] = portraitOf(0.25 * static_cast<double>(i), [drum](MelodyDraw &one) { return drum ? one.strokes(STROKES) : one.melody(scale("Dorian"), 2, CENTRE); });
				bool grows = true;
				for (std::size_t i = 1; i < at.size(); ++i)
					grows &= at[i].notes > at[i - 1].notes && at[i].force > at[i - 1].force && (drum && i > 2 ? at[i].ends > at[i - 1].ends : at[i].height > at[i - 1].height); // past the middle, a drum goes to both ends of its head
				std::printf("    %s, calm to full: %.1f, %.1f, %.1f, %.1f, %.1f notes a bar; force %.2f to %.2f; height %.1f to %.1f\n", drum ? "drum" : "melody", at[0].notes, at[1].notes, at[2].notes, at[3].notes, at[4].notes, at[0].force, at[4].force, at[0].height, at[4].height);
				ok &= check(grows && at[4].notes > 3.0 * at[0].notes && at[0].notes >= 1.0 && at[4].notes < (drum ? 15.5 : 14.0), drum ? "a drum: more strokes, stronger, lighter places, then the centre and the rim, step by step" : "a melody: more notes, stronger, higher, step by step");
			}
			return ok;
		}

		// Beside another drum that never stops, new or going on from what is there, and answering it.
		bool drumsAreFullAndGrounded()
		{
			const SequencerGrid grid{SequencerGrid::common, false, 2};
			const std::vector<HeardStep> busy(static_cast<std::size_t>(grid.count()), HeardStep{true, 0u});
			Company company;
			company.add(busy);
			bool deep = true;
			double full = 0.0, usual = 0.0;
			for (unsigned seed = 0; seed < DRAWS; ++seed)
			{
				const auto grounded = [&](const std::vector<DrawnStep> &steps) { return steps[0].gate && steps[0].note == STROKES.front().key; };
				MelodyDraw calm(grid, seed), high(grid, seed), on(grid, seed), answer(grid, seed);
				calm.among(company);
				const auto before = calm.strokes(STROKES);
				usual += static_cast<double>(notesOf(before).size());
				high.among(company);
				high.feel(1.0);
				const auto drawn = high.strokes(STROKES);
				full += static_cast<double>(notesOf(drawn).size());
				on.keep(before, DrawAll);
				on.feel(0.65);
				on.vary();
				answer.listen(busy, DrawAnswers);
				answer.feel(0.65);
				deep &= grounded(drawn) && grounded(on.strokes(STROKES)) && grounded(answer.strokes(STROKES));
			}
			const double bars = 2.0 * DRAWS;
			std::printf("    a drum beside a busy one: %.1f strokes a bar, %.1f at full intensity\n", usual / bars, full / bars);
			bool ok = check(deep, "past the threshold, the first step is always the deepest stroke");
			return ok & check(full > 12.0 * bars, "at full intensity a drum stays full beside another");
		}

		// An accent off the beat that comes back with the groove, and the last beat filled from the rim to the centre.
		bool drumsSurprise()
		{
			std::array<double, 2> accents{}, fills{};
			bool back = true;
			for (unsigned seed = 0; seed < DRAWS; ++seed)
				for (const std::size_t high : {0u, 1u})
				{
					MelodyDraw one({SequencerGrid::common, false, 4}, seed);
					one.feel(static_cast<double>(high));
					const auto steps = one.strokes(STROKES);
					const float usual = high == 1 ? 0.9f : 0.6f; // no other stroke off the beat is that strong
					bool accent = false;
					for (std::size_t i = 0; i < 16; ++i)
						if (i % 4 != 0 && steps[i].gate && steps[i].velocity > usual)
						{
							accent = true;
							back &= steps[i + 32].gate && steps[i + 32].note == steps[i].note && steps[i + 32].velocity > usual;
						}
					accents[high] += accent ? 1.0 : 0.0;
					bool filled = true;
					for (std::size_t i = 0; i < 4; ++i)
						filled &= steps[60 + i].gate && steps[60 + i].note == STROKES[3 - i].key;
					fills[high] += filled ? 1.0 : 0.0;
				}
			std::printf("    calm and full: an accent off the beat in %.0f and %.0f %% of the draws, a fill in %.0f and %.0f %%\n", 100.0 * accents[0] / DRAWS, 100.0 * accents[1] / DRAWS, 100.0 * fills[0] / DRAWS, 100.0 * fills[1] / DRAWS);
			bool ok = check(back, "an unexpected accent comes back with the groove");
			return ok & check(accents[1] > 2.0 * accents[0] && accents[0] > 0.0 && fills[0] < 0.05 * DRAWS && fills[1] > 0.3 * DRAWS && fills[1] < 0.75 * DRAWS, "the more intense, the more a drum surprises, and not always");
		}

		// Four parts drawn one after the other, as they are when they start together.
		bool leavesRoom()
		{
			const SequencerGrid grid{SequencerGrid::common, false, 2};
			double alone = 0.0, together = 0.0, met = 0.0, metAnyway = 0.0, dense = 0.0, sparse = 0.0, near = 0.0, away = 0.0;
			const auto heardAs = [&grid](const std::vector<DrawnStep> &steps)
			{
				std::vector<HeardStep> heard(static_cast<std::size_t>(grid.count()));
				for (std::size_t i = 0; i < heard.size(); ++i)
					heard[i] = {steps[i].gate, steps[i].gate ? 1u << steps[i].note % OCTAVE_SEMITONES : 0u};
				return heard;
			};
			const auto between = [](const std::vector<DrawnStep> &one, const std::vector<int> &strokes)
			{
				double shared = 0.0;
				for (std::size_t i = 1; i < one.size(); i += 2)
					shared += one[i].gate ? strokes[i] : 0;
				return shared;
			};
			for (unsigned seed = 0; seed < DRAWS; ++seed)
			{
				Company company;
				for (unsigned part = 0; part < 4; ++part)
				{
					MelodyDraw one(grid, 4 * seed + part), careless(grid, 4 * seed + part);
					one.among(company);
					const auto drawn = one.melody(scale("Dorian"), 2, CENTRE), free = careless.melody(scale("Dorian"), 2, CENTRE);
					together += static_cast<double>(notesOf(drawn).size());
					alone += static_cast<double>(notesOf(free).size());
					if (part > 0)
					{
						met += between(drawn, company.strokes);
						metAnyway += between(free, company.strokes);
					}
					company.add(heardAs(drawn));
				}
				for (const bool busy : {false, true})
				{
					Company other;
					std::vector<HeardStep> played(static_cast<std::size_t>(grid.count()));
					for (std::size_t i = 0; i < played.size(); i += busy ? 1 : 16)
						played[i].struck = true;
					other.add(played);
					other.registers.push_back(CENTRE);
					MelodyDraw one(grid, seed);
					one.among(other);
					const auto drawn = notesOf(one.melody(scale("Dorian"), 2, CENTRE)), free = notesOf(MelodyDraw(grid, seed).melody(scale("Dorian"), 2, CENTRE));
					(busy ? dense : sparse) += static_cast<double>(drawn.size());
					near += static_cast<double>(std::count_if(drawn.begin(), drawn.end(), [](int note) { return std::abs(note - CENTRE) <= 2; })) / static_cast<double>(drawn.size());
					away += static_cast<double>(std::count_if(free.begin(), free.end(), [](int note) { return std::abs(note - CENTRE) <= 2; })) / static_cast<double>(free.size());
				}
			}
			const double bars = 2.0 * DRAWS;
			std::printf("    four together: %.1f notes a bar, %.1f if nobody listened; met between the beats %.2f, else %.2f; beside a busy one %.1f, beside a quiet one %.1f; in its register %.0f %%, else %.0f %%\n", together / bars, alone / bars, met / bars, metAnyway / bars, dense / bars,
				sparse / bars, 50.0 * near / DRAWS, 50.0 * away / DRAWS);
			bool ok = check(together < 0.8 * alone && together > 0.35 * alone, "four tracks share the bar, none of them falls silent");
			ok &= check(met < 0.5 * metAnyway, "between the beats, each plays where the others do not");
			ok &= check(dense < 0.6 * sparse, "the more another plays, the less it does");
			return ok & check(near < 0.8 * away, "and it keeps out of its register");
		}

		bool goesOnFromWhatIsThere()
		{
			const SequencerGrid grid{SequencerGrid::common, false, 2};
			const auto count = [](const std::vector<DrawnStep> &steps) { return static_cast<int>(notesOf(steps).size()); };
			bool homes = true, inside = true, alive = true, moves = false;
			double stays = 0.0, fresh = 0.0, jump = 0.0, last = 0.0;
			int throws = 0;
			for (const bool drum : {false, true})
				for (unsigned seed = 0; seed < 40; ++seed)
				{
					const auto draw = [drum](MelodyDraw &one) { return drum ? one.strokes(STROKES) : one.melody(scale("Dorian"), 2, CENTRE); };
					MelodyDraw first(grid, seed);
					first.feel(0.0);
					auto now = draw(first);
					for (int turn = 1; turn <= 16; ++turn)
					{
						const double intensity = turn <= 10 ? 0.1 * turn : 1.0 - (turn - 10) / 6.0;
						MelodyDraw on(grid, 1000 * (seed + 1) + static_cast<unsigned>(turn)), anew(grid, 7000 * (seed + 1) + static_cast<unsigned>(turn));
						on.keep(now, DrawAll);
						on.feel(intensity);
						on.vary();
						anew.feel(intensity);
						const auto then = draw(on), other = draw(anew);
						const auto kept = [&](const std::vector<DrawnStep> &next)
						{
							int same = 0;
							for (std::size_t i = 0; i < now.size(); ++i)
								same += now[i].gate && next[i].gate && now[i].note == next[i].note ? 1 : 0;
							return static_cast<double>(same) / std::max(1, std::min(count(now), count(next)));
						};
						stays += kept(then);
						fresh += kept(other);
						jump = std::max(jump, static_cast<double>(std::abs(count(then) - count(now))) / std::max(count(then), count(now)));
						alive &= count(then) > 0;
						moves |= then.size() == now.size() && count(then) != count(now);
						for (const int note : notesOf(then))
							inside &= drum ? note >= 36 && note <= 39 : scale("Dorian").has((note - 2) % OCTAVE_SEMITONES);
						homes &= drum || (notesOf(then).back() - 2) % OCTAVE_SEMITONES == 0;
						if (turn == 10)
							last += count(then) / 80.0;
						now = then;
						++throws;
					}
				}
			std::printf("    from one throw to the next %.0f %% of the notes stay, %.0f %% if all is new; %.1f notes at the crest\n", 100.0 * stays / throws, 100.0 * fresh / throws, last);
			bool ok = check(stays > 0.7 * throws && fresh < 0.5 * throws, "most of what is played goes on");
			ok &= check(alive && moves && jump < 0.65 && last > 12.0, "it still follows its intensity up, and back");
			return ok & check(homes && inside, "in its scale, or its strokes, and it comes home");
		}

		bool sessionKeepsTheKey()
		{
			auto data = std::make_unique<SequencerData>(), back = std::make_unique<SequencerData>();
			const auto plain = data->toXml();
			bool ok = check(!plain->hasAttribute("root") && !plain->hasAttribute("scale") && data->keyScale.load() == MusicalScales::usual(), "nothing is written for the usual key");
			data->keyRoot.store(2);
			data->keyScale.store(MusicalScales::find("Yaman"));
			data->drawOf(3).what = DrawRhythm;
			data->drawOf(3).track = 1;
			data->drawOf(3).beside = DrawAlong;
			data->drawOf(2).wave = true;
			data->drawOf(1).joins = false;
			data->diceEvery = 8;
			data->waveStops = false;
			data->diceAuto = true;
			back->fromXml(*data->toXml());
			ok &= check(back->drawOf(3).what == DrawRhythm && back->drawOf(3).track == 1 && back->drawOf(3).beside == DrawAlong && back->drawOf(0).track == DrawRules::ALONE, "and how each track is drawn");
			ok &= check(back->keyRoot.load() == 2 && back->keyScale.load() == MusicalScales::find("Yaman"), "a session keeps the one that is chosen, by its name");
			ok &= check(back->drawOf(2).wave.load() && !back->drawOf(3).wave.load() && back->diceEvery.load() == 8 && !back->waveStops.load() && back->diceAuto.load(), "wave, interval, stop behaviour and automatic dice survive reopening");
			ok &= check(!back->drawOf(1).joins.load() && back->drawOf(0).joins.load(), "which tracks leave the dice of the sequencer alone");
			const PatternId child{0, 2, 1};
			data->inherit(child, {0, 2, 0});
			data->drawOf(child).wave.store(false);
			back->fromXml(*data->toXml());
			back->inherit(child, {0, 2, 0});
			ok &= check(back->drawOf(2).wave && !back->drawOf(child).wave, "a child that left the wave stays off after reopening");
			auto old = std::make_unique<juce::XmlElement>(*plain);
			old->getChildByName("TRACK")->setAttribute("wave", true);
			back->fromXml(*old);
			ok &= check(back->drawOf(0).wave && !back->isEdited(1) && !back->diceAuto, "legacy participation migrates without occupying empty scenes");
			back->fromXml(*plain);
			ok &= check(!back->drawOf(2).wave.load() && back->diceEvery.load() == dice::USUAL_EVERY && back->waveStops.load(), "an older one has no wave");
			ok &= check(back->drawOf(1).joins.load(), "and all its tracks follow the dice");
			return ok & check(back->keyRoot.load() == 0 && back->keyScale.load() == MusicalScales::usual(), "an older one has the usual key");
		}
	}

	bool MelodyDrawTest::run()
	{
		bool ok = scalesAreKnown();
		ok &= everyKeyAndMeter();
		ok &= goesLikeAMelody();
		ok &= tellsItsMode();
		ok &= answersItself();
		ok &= rhythmsAreKnown();
		ok &= keepsWhatItIsAsked();
		ok &= listensToAnother();
		ok &= drumsAreStruck();
		ok &= growsWithItsIntensity();
		ok &= drumsAreFullAndGrounded();
		ok &= drumsSurprise();
		ok &= leavesRoom();
		ok &= goesOnFromWhatIsThere();
		return ok & sessionKeepsTheKey();
	}
}
