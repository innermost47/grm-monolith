// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/MelodyDraw.h"
#include <algorithm>
#include <cmath>
#include "core/MelodyConstants.hpp"
#include "core/Tuning.h"

namespace instrument
{
	namespace
	{
		int distance(int a, int b) { return std::abs(a - b); }

		int semitonesAbove(int root, int note) { return ((note - root) % OCTAVE_SEMITONES + OCTAVE_SEMITONES) % OCTAVE_SEMITONES; }

		// Which of the seven degrees a semitone stands for, from 0. A tritone is a flat fifth where there is no other fifth.
		int degreeOf(const MusicalScale &scale, int semitones)
		{
			constexpr int DEGREE[OCTAVE_SEMITONES]{0, 1, 1, 2, 2, 3, 3, 4, 5, 5, 6, 6};
			return semitones == melody::TRITONE && !scale.has(7) ? 4 : DEGREE[semitones];
		}

		// Two notes that stand for one degree share its weight.
		double keyWeight(const MusicalScale &scale, int semitones)
		{
			if (!scale.has(semitones))
				return 0.0;
			const int degree = degreeOf(scale, semitones);
			int sharing = 0;
			for (int s = 0; s < OCTAVE_SEMITONES; ++s)
				sharing += scale.has(s) && degreeOf(scale, s) == degree ? 1 : 0;
			const bool minor = scale.has(3) && !scale.has(4);
			return (minor ? melody::MINOR : melody::MAJOR)[degree] / sharing;
		}
	}

	MelodyDraw::MelodyDraw(const SequencerGrid &g, unsigned seed) : grid(g), random(seed)
	{
		part = grid.barSteps();
		if (grid.barCount() > 1)
			return;
		// One bar alone asks and answers in its two halves, where a beat falls in its middle.
		const int half = grid.barSteps() / 2;
		if (2 * half == grid.barSteps() && grid.startsGroup(half))
			part = half;
	}

	int MelodyDraw::level(int step) const
	{
		const int inBar = step % grid.barSteps(), inUnit = inBar % grid.division();
		return inBar == 0 ? 0 : grid.startsGroup(step) ? 1 : inUnit == 0 || 2 * inUnit == grid.division() ? 2 : 3;
	}

	void MelodyDraw::keep(std::vector<DrawnStep> written, DrawWhat drawn)
	{
		const bool any = std::any_of(written.begin(), written.end(), [](const DrawnStep &one) { return one.gate; });
		kept = std::move(written);
		kept.resize(static_cast<std::size_t>(grid.count()));
		what = any ? drawn : DrawAll; // nothing to keep
	}

	void MelodyDraw::listen(std::vector<HeardStep> played, DrawBeside how)
	{
		const bool any = std::any_of(played.begin(), played.end(), [](const HeardStep &one) { return one.struck; });
		other = any ? std::move(played) : std::vector<HeardStep>{};
		if (any)
			other.resize(static_cast<std::size_t>(grid.count()));
		manner = how;
	}

	std::vector<bool> MelodyDraw::spread(int wanted, int steps)
	{
		std::vector<bool> places(static_cast<std::size_t>(std::max(1, steps)));
		for (int i = 0; i < steps; ++i)
			places[static_cast<std::size_t>(i)] = i * wanted % steps < wanted;
		return places;
	}

	std::vector<bool> MelodyDraw::evenly()
	{
		const int fewest = std::max(1, static_cast<int>(std::ceil(melody::FEWEST * part))), most = std::max(fewest, static_cast<int>(melody::MOST * part));
		auto places = spread(std::uniform_int_distribution<int>(fewest, most)(random), part);
		std::vector<int> starts;
		for (int i = 0; i < part; ++i)
			if (places[static_cast<std::size_t>(i)])
				starts.push_back(i);
		std::rotate(places.begin(), places.begin() + starts[std::uniform_int_distribution<std::size_t>(0, starts.size() - 1)(random)], places.end());
		return places;
	}

	double MelodyDraw::beside(int step, double likely) const
	{
		if (other.empty())
			return likely;
		const bool struck = other[static_cast<std::size_t>(step)].struck;
		if (manner == DrawAlong)
			return struck ? std::max(likely, melody::ALONG) : likely * melody::ASIDE;
		return struck ? likely * melody::OVER : std::min(melody::LIKELIEST, likely * melody::IN_SILENCE);
	}

	bool MelodyDraw::hearsAgain(int step) const
	{
		if (other.empty())
			return true;
		const auto from = other.begin() + step / part * part;
		return std::equal(from, from + part, other.begin());
	}

	std::vector<bool> MelodyDraw::rhythm(const double (&chances)[4])
	{
		const int count = grid.count();
		std::vector<bool> played(static_cast<std::size_t>(count));
		if (what == DrawPitches)
		{
			std::transform(kept.begin(), kept.end(), played.begin(), [](const DrawnStep &one) { return one.gate; });
			return played;
		}
		const bool alone = other.empty();
		const auto even = alone && chance(melody::EVEN_CHANCE) ? evenly() : std::vector<bool>{};
		for (int i = 0; i < count; ++i)
		{
			const auto at = static_cast<std::size_t>(i), place = static_cast<std::size_t>(i % part);
			const int turn = i / part;
			if (turn == 0 || !hearsAgain(i))
				played[at] = !even.empty() ? even[place] : (alone && i == 0) || chance(beside(i, chances[level(i)]));
			else if (turn % 2 == 0)
				played[at] = played[place];
			else
				played[at] = chance(!played[place] ? beside(i, melody::ADDED) : alone && place == 0 ? 1.0 : melody::KEPT);
		}
		if (std::find(played.begin(), played.end(), true) == played.end())
			played[0] = true;
		return played;
	}

	// A second, a seventh and a tritone grate, less so in passing.
	double MelodyDraw::agreement(int note, int step) const
	{
		double agrees = 1.0;
		const unsigned ringing = other.empty() ? 0u : other[static_cast<std::size_t>(step)].notes;
		for (int one = 0; one < OCTAVE_SEMITONES; ++one)
		{
			const int apart = semitonesAbove(one, note), interval = std::min(apart, OCTAVE_SEMITONES - apart);
			if ((ringing >> one & 1u) != 0 && (interval == 1 || interval == 2 || interval == melody::TRITONE))
				agrees *= level(step) <= 1 ? melody::DISSONANT_STRONG : melody::DISSONANT;
		}
		return agrees;
	}

	double MelodyDraw::weight(int note, int before, bool strong) const
	{
		const double key = keyWeight(scale, semitonesAbove(root, note)), away = note - centre;
		double w = (strong ? key * key : key) * std::exp(-0.5 * away * away / melody::RANGE_VARIANCE);
		if (before >= 0)
			w *= std::exp(-0.5 * (note - before) * (note - before) / melody::PROXIMITY_VARIANCE);
		return w;
	}

	int MelodyDraw::pick(const std::vector<int> &from, const std::vector<double> &weights)
	{
		return from[static_cast<std::size_t>(std::discrete_distribution<int>(weights.begin(), weights.end())(random))];
	}

	int MelodyDraw::next(int before, int step, int repeats)
	{
		std::vector<double> weights;
		double total = 0.0;
		for (const int note : notes)
		{
			const int leap = before >= 0 ? distance(note, before) : 0;
			// A tritone and a seventh are no leaps for a voice.
			const bool refused = (leap == 0 && before >= 0 && repeats >= melody::MOST_REPEATS) || leap == melody::TRITONE || leap == 10 || leap == 11 || leap > melody::WIDEST_LEAP;
			weights.push_back(refused ? 0.0 : weight(note, before, level(step) <= 1) * agreement(note, step));
			total += weights.back();
		}
		return total > 0.0 ? pick(notes, weights) : before;
	}

	int MelodyDraw::home(int near, int semitones) const
	{
		int best = -1;
		for (const int note : notes)
			if (semitonesAbove(root, note) == semitones && (best < 0 || distance(note, near) < distance(best, near)))
				best = note;
		return best;
	}

	int MelodyDraw::neighbour(int note, int way) const
	{
		const auto at = std::lower_bound(notes.begin(), notes.end(), note) - notes.begin() + way;
		return at >= 0 && at < static_cast<std::ptrdiff_t>(notes.size()) ? notes[static_cast<std::size_t>(at)] : note;
	}

	std::vector<DrawnStep> MelodyDraw::written(const std::vector<bool> &played)
	{
		std::vector<DrawnStep> steps(played.size());
		std::uniform_real_distribution<double> spread(-melody::LOUDNESS_SPREAD, melody::LOUDNESS_SPREAD);
		for (std::size_t i = 0; i < steps.size(); ++i)
		{
			steps[i].gate = played[i];
			if (what == DrawPitches)
			{
				steps[i] = kept[i];
				continue;
			}
			steps[i].note = what == DrawRhythm ? kept[i].note : steps[i].note;
			steps[i].velocity = static_cast<float>(std::clamp(melody::LOUDNESS[level(static_cast<int>(i))] + spread(random), 0.0, 1.0));
		}
		return steps;
	}

	std::vector<DrawnStep> MelodyDraw::melody(const MusicalScale &of, int from, int middle, int lowest)
	{
		scale = of;
		root = Tuning::pitchClass(from);
		low = std::clamp(lowest, SEQ_NOTE_MIN, SEQ_NOTE_MAX - OCTAVE_SEMITONES);
		centre = std::clamp(middle, low + OCTAVE_SEMITONES / 2, SEQ_NOTE_MAX);
		notes.clear();
		for (int note = low; note <= SEQ_NOTE_MAX; ++note)
			if (scale.has(semitonesAbove(root, note)))
				notes.push_back(note);

		auto steps = written(rhythm(melody::NOTE_CHANCE));
		std::vector<int> played;
		for (int i = 0; i < static_cast<int>(steps.size()); ++i)
			if (steps[static_cast<std::size_t>(i)].gate)
				played.push_back(i);
		const auto at = [&](std::size_t n) -> DrawnStep & { return steps[static_cast<std::size_t>(played[n])]; };
		if (what == DrawRhythm)
		{
			join(steps, played);
			return steps;
		}
		const std::size_t last = played.size() - 1;
		int before = -1, repeats = 0;
		for (std::size_t n = 0; n < played.size(); ++n)
		{
			const int step = played[n], turn = step / part;
			const bool closes = n == last || played[n + 1] / part != turn;
			int note;
			if (n == last)
				note = home(before >= 0 ? before : centre, 0); // it comes home
			else if (n + 1 == last)
			{
				// By the note beside it, from above or from below.
				const int end = home(before >= 0 ? before : centre, 0);
				const int over = neighbour(end, 1), under = neighbour(end, -1);
				note = pick({over, under}, {std::max(1e-12, weight(over, before, false)), std::max(1e-12, weight(under, before, false))});
			}
			else if (closes && turn % 2 == 0 && scale.has(7))
				note = home(before >= 0 ? before : centre, 7); // the question stays open, on the fifth
			else if (turn > 0 && turn % 2 == 0 && hearsAgain(step) && step % part < part / 2 && steps[static_cast<std::size_t>(step % part)].gate)
				note = steps[static_cast<std::size_t>(step % part)].note; // the opening comes back
			else
				note = next(before, step, repeats);
			repeats = note == before ? repeats + 1 : 0;
			before = at(n).note = note;
		}
		// A silent step keeps the note before it: another rhythm finds the same melody.
		for (std::size_t i = 0, at = 0; i < steps.size(); ++i)
		{
			at = steps[i].gate ? i : at;
			steps[i].note = steps[steps[at].gate ? at : static_cast<std::size_t>(played.front())].note;
		}
		if (what == DrawAll)
			join(steps, played);
		return steps;
	}

	void MelodyDraw::join(std::vector<DrawnStep> &steps, const std::vector<int> &played)
	{
		for (std::size_t n = 0; n < played.size(); ++n)
		{
			auto &one = steps[static_cast<std::size_t>(played[n])];
			const bool last = n + 1 == played.size();
			const int until = last ? static_cast<int>(steps.size()) : played[n + 1];
			const int leap = last ? 0 : distance(one.note, steps[static_cast<std::size_t>(until)].note);
			one.slide = until == played[n] + 1 && leap > 0 && leap <= melody::SLIDE_REACH && chance(melody::SLIDE_CHANCE);
			one.hold = !one.slide && until > played[n] + 1 && chance(melody::HOLD_CHANCE);
		}
	}

	std::vector<DrawnStep> MelodyDraw::strokes(std::vector<StrokeSpot> spots)
	{
		if (spots.empty())
			return std::vector<DrawnStep>(static_cast<std::size_t>(grid.count()));
		if (what == DrawRhythm)
			return written(rhythm(melody::STROKE_CHANCE));
		std::stable_sort(spots.begin(), spots.end(), [](const StrokeSpot &a, const StrokeSpot &b) { return a.landing < b.landing; });
		std::vector<int> keys;
		for (const auto &spot : spots)
			keys.push_back(spot.key);
		auto steps = written(rhythm(melody::STROKE_CHANCE));
		for (int i = 0; i < static_cast<int>(steps.size()); ++i)
		{
			auto &one = steps[static_cast<std::size_t>(i)];
			const auto &opening = steps[static_cast<std::size_t>(i % part)];
			if (i >= part && opening.gate && i / part % 2 == 0 && hearsAgain(i))
			{
				one.note = opening.note; // a groove comes back whole
				continue;
			}
			std::vector<double> weights;
			for (std::size_t k = 0; k < keys.size(); ++k)
			{
				const double place = keys.size() > 1 ? static_cast<double>(k) / static_cast<double>(keys.size() - 1) : 0.0;
				const double away = (place - melody::STROKE_PLACE[level(i)]) / melody::STROKE_SPREAD;
				weights.push_back(std::exp(-0.5 * away * away));
			}
			one.note = pick(keys, weights);
		}
		return steps;
	}
}
