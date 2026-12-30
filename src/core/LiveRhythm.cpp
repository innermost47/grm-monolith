// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/LiveRhythm.h"
#include <algorithm>
#include "core/GrooveConstants.hpp"
#include "core/LiveConstants.hpp"
#include "core/MusicalScales.h"
#include "core/Ornaments.h"
#include "core/StrokeParts.h"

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

	void LiveRhythm::drums(const WrittenSheet &written, const StrokeSpot *spots, int count, LivePlan &plan) const
	{
		const auto base = baseOf(written, true);
		const StrokeParts parts(spots, count, idea);
		auto all = base;
		Ornaments(grid, parts, seconds, idea).around(base, all);
		const float loud = loudness(written);
		for (int i = base.count; i < all.count; ++i)
			if (const auto &one = all.strokes[static_cast<std::size_t>(i)]; one.at < limit)
				plan.add({one.at, until(written, one.at), one.key / MIDI_KEY_COUNT, one.key % MIDI_KEY_COUNT, loud * one.velocity, one.rank});
		std::sort(plan.begin(), plan.end(), [](const LiveStroke &a, const LiveStroke &b) { return a.at < b.at; });
	}

	void LiveRhythm::melody(const WrittenSheet &written, const MusicalScale &scale, int root, LivePlan &plan) const
	{
		if (written.count == 0)
			return;
		const auto base = baseOf(written, false);
		const StrokeSpot one{};
		const StrokeParts parts(&one, 1, idea);
		auto all = base;
		Ornaments(grid, parts, seconds, idea).around(base, all, false);
		const float loud = loudness(written);
		const auto &notes = written.strokes;
		for (int i = base.count; i < all.count; ++i)
		{
			const auto &found = all.strokes[static_cast<std::size_t>(i)];
			const bool sounds = std::any_of(written.begin(), written.end(), [&](const WrittenStroke &note) { return note.at <= found.at && found.at < note.end - live::APART; });
			if (found.at < limit && !sounds)
				plan.add({found.at, until(written, found.at), notes[0].module, 0, loud * found.velocity, found.rank + live::PASSING});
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
