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

	void MelodyDraw::among(Company others)
	{
		company = std::move(others);
		company.strokes.resize(static_cast<std::size_t>(grid.count()));
		company.notes.resize(static_cast<std::size_t>(grid.count()));
	}

	std::vector<bool> MelodyDraw::evenly(const RhythmRules &rules, double room)
	{
		const int fewest = std::max(1, static_cast<int>(std::ceil(law(rules.fewest) * room * part))), most = std::max(fewest, static_cast<int>(law(rules.most) * room * part));
		auto places = spread(std::uniform_int_distribution<int>(fewest, most)(random), part);
		// From one of its notes, one that meets the others the least between the beats.
		std::vector<int> starts;
		int fewestMet = grid.count() * (company.players + 1);
		for (int i = 0; i < part; ++i)
		{
			if (!places[static_cast<std::size_t>(i)])
				continue;
			int met = 0;
			for (int step = 0; step < part && company.players > 0; ++step)
				met += places[static_cast<std::size_t>((step + i) % part)] && level(step) > 1 ? company.strokes[static_cast<std::size_t>(step)] : 0;
			if (met < fewestMet)
				starts.clear();
			if (met <= fewestMet)
				starts.push_back(i);
			fewestMet = std::min(met, fewestMet);
		}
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

	double MelodyDraw::roomFor(const RhythmRules &rules) const
	{
		if (!minds())
			return 1.0;
		double alone = 0.0;
		int struck = 0;
		for (int i = 0; i < grid.count(); ++i)
		{
			alone += law(rules.chance[level(i)]);
			struck += company.strokes[static_cast<std::size_t>(i)];
		}
		const double left = std::clamp(1.0 + melody::EACH_MORE * company.players - struck / alone, melody::LEAST_ROOM, 1.0);
		return 1.0 - law(rules.heed) * (1.0 - left);
	}

	double MelodyDraw::likely(int step, const RhythmRules &rules, double room) const
	{
		const int strong = level(step);
		double chance = law(rules.chance[strong]) * (strong > 0 ? room : 1.0);
		if (minds() && strong > 1)
			chance /= 1.0 + law(rules.heed) * company.strokes[static_cast<std::size_t>(step)];
		return beside(step, chance);
	}

	bool MelodyDraw::hearsAgain(int step) const
	{
		if (other.empty())
			return true;
		const auto from = other.begin() + step / part * part;
		return std::equal(from, from + part, other.begin());
	}

	std::vector<bool> MelodyDraw::rhythm(const RhythmRules &rules)
	{
		const int count = grid.count();
		std::vector<bool> played(static_cast<std::size_t>(count));
		if (what == DrawPitches)
		{
			std::transform(kept.begin(), kept.end(), played.begin(), [](const DrawnStep &one) { return one.gate; });
			return played;
		}
		if (varies)
			return varied(rules);
		const bool alone = other.empty();
		const double room = roomFor(rules);
		const auto even = alone && chance(melody::EVEN_CHANCE) ? evenly(rules, room) : std::vector<bool>{};
		for (int i = 0; i < count; ++i)
		{
			const auto at = static_cast<std::size_t>(i), place = static_cast<std::size_t>(i % part);
			const int turn = i / part;
			if (turn == 0 || !hearsAgain(i))
				played[at] = !even.empty() ? even[place] : (alone && i == 0) || chance(likely(i, rules, room));
			else if (turn % 2 == 0)
				played[at] = played[place];
			else
				played[at] = chance(!played[place] ? beside(i, law(melody::ADDED)) : alone && place == 0 ? 1.0 : law(rules.kept));
		}
		if (std::find(played.begin(), played.end(), true) == played.end())
			played[0] = true;
		return played;
	}

	int MelodyDraw::change(std::vector<bool> &played, const std::vector<double> &likely, bool more)
	{
		std::vector<int> places;
		std::vector<double> weights;
		double total = 0.0;
		for (int i = 0; i < grid.count(); ++i)
			if (played[static_cast<std::size_t>(i)] != more)
			{
				places.push_back(i);
				weights.push_back(more ? likely[static_cast<std::size_t>(i)] : std::max(0.0, 1.0 - likely[static_cast<std::size_t>(i)]));
				total += weights.back();
			}
		if (total <= 0.0 || (!more && places.size() < 2))
			return 0;
		const int chosen = pick(places, weights), turn = chosen / part;
		int moved = 0;
		for (int i = chosen % part; i < grid.count(); i += part)
			if (const auto at = static_cast<std::size_t>(i); i == chosen || (turn % 2 == 0 && i / part % 2 == 0 && played[at] != more && hearsAgain(i) && hearsAgain(chosen)))
			{
				played[at] = more;
				++moved;
			}
		return moved;
	}

	std::vector<bool> MelodyDraw::varied(const RhythmRules &rules)
	{
		std::vector<bool> played(kept.size());
		std::transform(kept.begin(), kept.end(), played.begin(), [](const DrawnStep &one) { return one.gate; });
		std::vector<double> likelihood(kept.size());
		const double room = roomFor(rules);
		double wanted = 0.0;
		for (int i = 0; i < grid.count(); ++i)
			wanted += likelihood[static_cast<std::size_t>(i)] = likely(i, rules, room);
		const auto now = static_cast<int>(std::count(played.begin(), played.end(), true)), then = std::max(1, static_cast<int>(std::lround(wanted)));
		const int most = std::max(1, static_cast<int>(std::ceil(melody::CHANGED * std::max(now, then))));
		const int moves = std::min(most, std::abs(then - now));
		for (int moved = 0; moved < moves;)
		{
			const int here = change(played, likelihood, then > now);
			if (here == 0)
				break;
			moved += here;
		}
		if (moves < most && chance(melody::EXCHANGED) && change(played, likelihood, false) > 0) // the same number, elsewhere
			change(played, likelihood, true);
		if (std::find(played.begin(), played.end(), true) == played.end())
			played[0] = true;
		return played;
	}

	// A second, a seventh and a tritone grate, less so in passing.
	double MelodyDraw::agreement(int note, int step) const
	{
		double agrees = 1.0;
		const auto at = static_cast<std::size_t>(step);
		const unsigned ringing = (other.empty() ? 0u : other[at].notes) | (company.notes.empty() ? 0u : company.notes[at]);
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
		double w = (strong ? key * key : key) * std::exp(-0.5 * away * away / (melody::RANGE_VARIANCE * law(melody::RANGE_WIDTH)));
		for (const double taken : company.registers)
			w *= 1.0 - melody::CROWDED * std::exp(-0.5 * (note - taken) * (note - taken) / melody::CROWD_VARIANCE);
		if (before >= 0)
			w *= std::exp(-0.5 * (note - before) * (note - before) / (melody::PROXIMITY_VARIANCE * law(melody::PROXIMITY_WIDTH)));
		return w;
	}

	int MelodyDraw::pick(const std::vector<int> &from, const std::vector<double> &weights)
	{
		return from[static_cast<std::size_t>(std::discrete_distribution<int>(weights.begin(), weights.end())(random))];
	}

	int MelodyDraw::next(int before, int step, int repeats, int after)
	{
		std::vector<double> weights;
		double total = 0.0;
		for (const int note : notes)
		{
			const int leap = before >= 0 ? distance(note, before) : 0;
			// A tritone and a seventh are no leaps for a voice.
			const bool refused = (leap == 0 && before >= 0 && repeats >= std::lround(law(melody::MOST_REPEATS))) || leap == melody::TRITONE || leap == 10 || leap == 11 || leap > law(melody::WIDEST_LEAP);
			const double onward = after >= 0 ? std::exp(-0.5 * (note - after) * (note - after) / (melody::PROXIMITY_VARIANCE * law(melody::PROXIMITY_WIDTH))) : 1.0;
			weights.push_back(refused ? 0.0 : weight(note, before, level(step) <= 1) * agreement(note, step) * onward);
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
		const double wide = law(melody::LOUDNESS_SPREAD);
		std::uniform_real_distribution<double> spread(-wide, wide);
		for (std::size_t i = 0; i < steps.size(); ++i)
		{
			steps[i].gate = played[i];
			if (what == DrawPitches)
			{
				steps[i] = kept[i];
				continue;
			}
			steps[i].note = what == DrawRhythm ? kept[i].note : steps[i].note;
			double force = law(melody::LOUDNESS[level(static_cast<int>(i))]) + spread(random);
			if (played[i] && stays(static_cast<int>(i)))
			{
				steps[i] = kept[i];
				force = kept[i].velocity + melody::FORCE_WAY * (force - kept[i].velocity);
			}
			steps[i].velocity = static_cast<float>(std::clamp(force, 0.0, 1.0));
		}
		return steps;
	}

	std::vector<DrawnStep> MelodyDraw::melody(const MusicalScale &of, int from, int middle, int lowest)
	{
		scale = of;
		root = Tuning::pitchClass(from);
		low = std::clamp(lowest, SEQ_NOTE_MIN, SEQ_NOTE_MAX - OCTAVE_SEMITONES);
		centre = std::clamp(middle + static_cast<int>(std::lround(law(melody::LIFT))), low + OCTAVE_SEMITONES / 2, SEQ_NOTE_MAX);
		notes.clear();
		for (int note = low; note <= SEQ_NOTE_MAX; ++note)
			if (scale.has(semitonesAbove(root, note)))
				notes.push_back(note);

		auto steps = written(rhythm(melody::NOTES));
		std::vector<int> played;
		for (int i = 0; i < static_cast<int>(steps.size()); ++i)
			if (steps[static_cast<std::size_t>(i)].gate)
				played.push_back(i);
		if (what == DrawRhythm)
		{
			join(steps, played);
			return steps;
		}
		varies ? singOn(steps, played) : sing(steps, played);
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

	void MelodyDraw::sing(std::vector<DrawnStep> &steps, const std::vector<int> &played)
	{
		const auto at = [&](std::size_t n) -> DrawnStep & { return steps[static_cast<std::size_t>(played[n])]; };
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
	}

	bool MelodyDraw::echoes(const std::vector<DrawnStep> &steps, int step) const
	{
		const auto at = static_cast<std::size_t>(step), opening = static_cast<std::size_t>(step % part);
		const int turn = step / part;
		return turn > 0 && turn % 2 == 0 && steps[opening].gate && hearsAgain(step) && (!stays(step) || (kept[opening].gate && kept[opening].note == kept[at].note));
	}

	// Each new note stands between the ones around it. One that moves takes its echo with it, and the last one still comes home.
	void MelodyDraw::singOn(std::vector<DrawnStep> &steps, const std::vector<int> &played)
	{
		const std::size_t last = played.size() - 1;
		const auto holds = [&](int step) { return stays(step) && scale.has(semitonesAbove(root, kept[static_cast<std::size_t>(step)].note)); };
		int before = -1, repeats = 0;
		for (std::size_t n = 0; n < played.size(); ++n)
		{
			const int step = played[n];
			auto &one = steps[static_cast<std::size_t>(step)];
			int note = one.note;
			if (n == last)
				note = holds(step) && semitonesAbove(root, note) == 0 ? note : home(before >= 0 ? before : centre, 0);
			else if (echoes(steps, step))
				note = steps[static_cast<std::size_t>(step % part)].note;
			else if (!holds(step) || chance(law(melody::RENOTED)))
				note = next(before, step, repeats, holds(played[n + 1]) ? kept[static_cast<std::size_t>(played[n + 1])].note : -1);
			repeats = note == before ? repeats + 1 : 0;
			before = one.note = note >= 0 ? note : home(centre, 0);
		}
	}

	void MelodyDraw::join(std::vector<DrawnStep> &steps, const std::vector<int> &played)
	{
		for (std::size_t n = 0; n < played.size(); ++n)
		{
			auto &one = steps[static_cast<std::size_t>(played[n])];
			const bool last = n + 1 == played.size();
			const int until = last ? static_cast<int>(steps.size()) : played[n + 1];
			const auto same = [&](int step) { return stays(step) && steps[static_cast<std::size_t>(step)].note == kept[static_cast<std::size_t>(step)].note; };
			const auto none = [&](int from) { return std::none_of(kept.begin() + from, kept.begin() + until, [](const DrawnStep &was) { return was.gate; }); };
			if (same(played[n]) && (last || same(until)) && none(played[n] + 1))
				continue;
			const int leap = last ? 0 : distance(one.note, steps[static_cast<std::size_t>(until)].note);
			one.slide = until == played[n] + 1 && leap > 0 && leap <= melody::SLIDE_REACH && chance(law(melody::SLIDE_CHANCE));
			one.hold = !one.slide && until > played[n] + 1 && chance(law(melody::HOLD_CHANCE));
		}
	}

	std::vector<bool> MelodyDraw::beaten(bool grounded)
	{
		auto played = rhythm(melody::STROKES);
		if (grounded && what != DrawPitches)
			played[0] = true;
		return played;
	}

	std::vector<DrawnStep> MelodyDraw::strokes(std::vector<StrokeSpot> spots)
	{
		if (spots.empty())
			return std::vector<DrawnStep>(static_cast<std::size_t>(grid.count()));
		const bool grounded = law.reaches(melody::GROUNDED);
		if (what == DrawRhythm)
		{
			auto steps = written(beaten(grounded));
			surprise(steps, {});
			return steps;
		}
		std::stable_sort(spots.begin(), spots.end(), [](const StrokeSpot &a, const StrokeSpot &b) { return a.landing < b.landing; });
		std::vector<int> keys;
		for (const auto &spot : spots)
			keys.push_back(spot.key);
		auto steps = written(beaten(grounded));
		for (int i = 0; i < static_cast<int>(steps.size()); ++i)
		{
			auto &one = steps[static_cast<std::size_t>(i)];
			if (grounded && i == 0)
				one.note = keys.front();
			else if (echoes(steps, i))
				one.note = steps[static_cast<std::size_t>(i % part)].note; // a groove comes back whole
			else if (!stays(i) || !one.gate || std::find(keys.begin(), keys.end(), one.note) == keys.end() || chance(law(melody::RENOTED)))
				one.note = strokeOn(spots, keys, i);
		}
		surprise(steps, keys);
		return steps;
	}

	void MelodyDraw::surprise(std::vector<DrawnStep> &steps, const std::vector<int> &keys)
	{
		if (what == DrawPitches)
			return;
		std::vector<int> places;
		std::vector<double> weights;
		for (int i = 0; i < part; ++i)
			if (level(i) > 1)
			{
				places.push_back(i);
				weights.push_back(beside(i, level(i + 1) <= 1 ? melody::AHEAD : melody::OFF_BEAT));
			}
		if (!places.empty() && chance(law(melody::SURPRISE)))
		{
			const int place = pick(places, weights);
			const bool deep = chance(melody::DEEP_ACCENT), missing = chance(melody::MISSING_BEAT);
			for (int i = place; i < grid.count(); i += 2 * part) // wherever the question comes back
			{
				auto &one = steps[static_cast<std::size_t>(i)];
				one.gate = true;
				one.velocity = static_cast<float>(law(melody::ACCENT));
				if (!keys.empty())
					one.note = deep ? keys.front() : keys.back();
				if (missing && i + 1 < grid.count() && level(i + 1) == 1)
					steps[static_cast<std::size_t>(i + 1)].gate = false;
			}
		}
		if (grid.barCount() > 1 && chance(law(melody::FILL)))
			fill(steps, keys);
	}

	void MelodyDraw::fill(std::vector<DrawnStep> &steps, const std::vector<int> &keys) const
	{
		const int last = grid.count() - 1;
		int from = last;
		while (from > 0 && level(from) > 1)
			--from;
		for (int i = from; i <= last; ++i)
		{
			const double along = last > from ? static_cast<double>(i - from) / (last - from) : 1.0;
			auto &one = steps[static_cast<std::size_t>(i)];
			one.gate = true;
			one.velocity = static_cast<float>(law(melody::ACCENT) * (melody::FILL_FROM + (1.0 - melody::FILL_FROM) * along));
			if (!keys.empty())
				one.note = keys[static_cast<std::size_t>(std::lround((1.0 - along) * static_cast<double>(keys.size() - 1)))];
		}
	}

	int MelodyDraw::strokeOn(const std::vector<StrokeSpot> &spots, const std::vector<int> &keys, int step)
	{
		std::vector<double> weights;
		if (chance(law(melody::ENDS)))
		{
			const double end = chance(melody::CENTRE_CHANCE[level(step)]) ? spots.front().landing : spots.back().landing;
			for (const auto &spot : spots)
			{
				const double away = (spot.landing - end) / melody::END_WIDTH;
				weights.push_back(std::exp(-0.5 * away * away));
			}
			return pick(keys, weights);
		}
		for (std::size_t k = 0; k < keys.size(); ++k)
		{
			const double place = keys.size() > 1 ? static_cast<double>(k) / static_cast<double>(keys.size() - 1) : 0.0;
			const double away = (place - melody::STROKE_PLACE[level(step)] * law(melody::STROKE_REACH)) / law(melody::STROKE_SPREAD);
			weights.push_back(std::exp(-0.5 * away * away));
		}
		return pick(keys, weights);
	}
}
