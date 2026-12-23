// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/MelodyDrawTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <set>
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
			ok &= check(gated[0] / bars > gated[1] / (3 * bars) && gated[1] / 3 > gated[2] / 4 && gated[2] / 4 > gated[3] / 8, "the stronger the place, the likelier a note");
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

		bool sessionKeepsTheKey()
		{
			auto data = std::make_unique<SequencerData>(), back = std::make_unique<SequencerData>();
			const auto plain = data->toXml();
			bool ok = check(!plain->hasAttribute("root") && !plain->hasAttribute("scale") && data->keyScale.load() == MusicalScales::usual(), "nothing is written for the usual key");
			data->keyRoot.store(2);
			data->keyScale.store(MusicalScales::find("Yaman"));
			back->fromXml(*data->toXml());
			ok &= check(back->keyRoot.load() == 2 && back->keyScale.load() == MusicalScales::find("Yaman"), "a session keeps the one that is chosen, by its name");
			back->fromXml(*plain);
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
		ok &= drumsAreStruck();
		return ok & sessionKeepsTheKey();
	}
}
