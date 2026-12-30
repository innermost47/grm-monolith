// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/feel/answer/LiveRhythm.h"
#include <algorithm>
#include <cmath>
#include "core/feel/answer/TimingConstants.hpp"
#include "core/feel/answer/GrooveConstants.hpp"
#include "core/feel/answer/LiveConstants.hpp"
#include "core/feel/MirrorConstants.hpp"
#include "core/tuning/MusicalScales.h"
#include "core/feel/answer/Ornaments.h"
#include "core/rolls/Rolls.h"
#include "core/feel/answer/StrokeParts.h"

namespace instrument
{
	namespace
	{
		constexpr int SIDE = 32; // what is asked of chance: from below or from above

		GrooveSheet baseOf(const WrittenSheet &written, bool spotted)
		{
			GrooveSheet base;
			for (const auto &one : written)
				base.add({one.at, spotted ? LiveRhythm::spotKey(one.module, one.key) : 1, one.velocity, 0.0});
			return base;
		}

		int degreeFrom(int key, int way, const MusicalScale &scale, int root)
		{
			for (int k = 1; k <= OCTAVE_SEMITONES; ++k)
				if (scale.has(key + way * k - root))
					return key + way * k;
			return key;
		}
	}

	float LiveRhythm::loudness(const WrittenSheet &written)
	{
		double sum = 0.0;
		for (const auto &one : written)
			sum += one.velocity;
		return written.count > 0 ? static_cast<float>(sum / written.count) : 0.0f;
	}

	double LiveRhythm::until(const WrittenSheet &written, double at) const
	{
		double end = at + live::SHARE;
		for (const auto &one : written)
			if (one.at > at)
				end = std::min(end, one.at - live::APART);
		return std::max(end, at + live::LEAST);
	}

	void LiveRhythm::drums(const WrittenSheet &written, const StrokeSpot *spots, int count, bool fingers, LivePlan &plan) const
	{
		const auto base = baseOf(written, true);
		const StrokeParts parts(spots, count, idea);
		auto all = base;
		Ornaments(grid, parts, seconds, idea, lean).around(base, all);
		if (fingers) // last: a roll that is only possible takes no room from the others
			Rolls(grid, parts, seconds, idea).towards(base, all);
		const float loud = loudness(written);
		for (int i = base.count; i < all.count; ++i)
			if (const auto &one = all.strokes[static_cast<std::size_t>(i)]; one.at < limit)
			{
				LiveStroke added{one.at, one.roll != 0 ? one.at + live::LEAST : until(written, one.at), one.key / MIDI_KEY_COUNT, one.key % MIDI_KEY_COUNT, loud, one.rank};
				added.share = one.velocity;
				added.roll = one.roll;
				added.start = one.start;
				plan.add(added);
			}
		std::sort(plan.begin(), plan.end(), [](const LiveStroke &a, const LiveStroke &b) { return a.at != b.at ? a.at < b.at : a.roll > b.roll; }); // a roll says first whether it takes the hands
	}

	void LiveRhythm::twice(const WrittenSheet &written, LivePlan &plan) const
	{
		const double bar = grid.barQuarters() / grid.quarters();
		const bool fine = 0.5 * seconds >= mirror::HANDY; // his hands can go between two steps
		const int before = plan.count;
		for (const auto &one : written)
		{
			if (one.at < 0.0)
				continue;
			const double start = std::floor(one.at / bar + 1.0e-9) * bar, inside = 0.5 * (one.at - start);
			for (const double at : {start + inside, start + inside + 0.5 * bar})
			{
				if (at >= limit || (!fine && std::abs(at - std::round(at)) > live::LEAST))
					continue;
				const auto there = [&](const auto &other) { return other.module == one.module && std::abs(other.at - at) < live::LEAST; };
				if (std::any_of(written.begin(), written.end(), there))
					continue;
				LiveStroke added{at, until(written, at), one.module, one.key, one.velocity * static_cast<float>(mirror::TWICE)};
				added.doubles = true;
				if (const auto same = std::find_if(plan.begin(), plan.end(), [&](const LiveStroke &other) { return other.roll == 0 && there(other); }); same != plan.end())
				{
					if (!same->doubles)
						*same = added; // an ornament stands there: it is the rhythm itself now
				}
				else
					plan.add(added);
			}
		}
		if (plan.count != before)
			std::sort(plan.begin(), plan.end(), [](const LiveStroke &a, const LiveStroke &b) { return a.at != b.at ? a.at < b.at : a.roll > b.roll; });
	}

	HalfTime LiveRhythm::half(const WrittenSheet &written, const SequencerGrid &grid, int module)
	{
		HalfTime found;
		const int count = grid.barSteps();
		found.step = grid.quarters();
		for (const auto &one : written)
		{
			const auto step = std::lround(one.at);
			if (one.module != module || step < 0 || step >= static_cast<long>(found.aside.size()) || step % count == 0) // the first beat stays
				continue;
			const double start = static_cast<double>(step / count * count), at = one.at - start;
			// Twice as slow, a stroke of the bar would come there.
			const bool stays = std::any_of(written.begin(), written.end(), [&](const WrittenStroke &other) { return other.at >= start && std::abs(2.0 * (other.at - start) - at) < live::LEAST; });
			if (!stays)
				found.aside.set(static_cast<std::size_t>(step));
		}
		return found;
	}

	void LiveRhythm::melody(const WrittenSheet &written, const MusicalScale &scale, int root, LivePlan &plan) const
	{
		if (written.count == 0)
			return;
		const auto base = baseOf(written, false);
		const StrokeSpot one{};
		const StrokeParts parts(&one, 1, idea);
		auto all = base;
		Ornaments(grid, parts, seconds, idea, lean).around(base, all, false);
		const float loud = loudness(written);
		const auto &notes = written.strokes;
		for (int i = base.count; i < all.count; ++i)
		{
			const auto &found = all.strokes[static_cast<std::size_t>(i)];
			const bool sounds = std::any_of(written.begin(), written.end(), [&](const WrittenStroke &note) { return note.at <= found.at && found.at < note.end - live::APART; });
			if (found.at < limit && !sounds)
			{
				LiveStroke passing{found.at, until(written, found.at), notes[0].module, 0, loud, found.rank + live::PASSING};
				passing.share = static_cast<float>(timing::PASSING);
				plan.add(passing);
			}
		}
		std::sort(plan.begin(), plan.end(), [](const LiveStroke &a, const LiveStroke &b) { return a.at < b.at; });

		// Each silence from its end: the last leads to the note that comes, by the degree next to it.
		int gap = -1, walk = 0;
		for (int i = plan.count - 1; i >= 0; --i)
		{
			auto &passing = plan[i];
			const auto after = std::find_if(written.begin(), written.end(), [&](const WrittenStroke &note) { return note.at > passing.at; });
			const int next = after == written.end() ? 0 : static_cast<int>(after - written.begin());
			const auto &to = notes[static_cast<std::size_t>(next)], &from = notes[static_cast<std::size_t>((next + written.count - 1) % written.count)];
			const int side = from.key != to.key ? (from.key > to.key ? 1 : -1) : idea(next, SIDE) < 0.5 ? -1 : 1;
			if (after != written.end() ? next != gap : gap != written.count)
				walk = to.key;
			gap = after != written.end() ? next : written.count;
			const int wanted = degreeFrom(walk, side, scale, root);
			walk = from.key != to.key && side * (wanted - from.key) >= 0 ? degreeFrom(to.key, -side, scale, root) : wanted; // there already: from the other side
			passing.key = walk;
		}
	}
}
