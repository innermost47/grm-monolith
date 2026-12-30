// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/feel/answer/LiveEntry.h"
#include <algorithm>
#include <cmath>
#include "core/feel/answer/Groove.h"
#include "core/feel/answer/GrooveConstants.hpp"
#include "core/feel/answer/LiveConstants.hpp"
#include "core/feel/answer/Ornaments.h"

namespace instrument
{
	int LiveEntry::listen(const FeelFigure &heard, double barStart, double now, Heard &strokes) const
	{
		const double bar = grid.barQuarters();
		const int count = grid.barSteps();
		int found = 0;
		heard.between(now - bar, now, [&](const FigureStroke &one)
		{
			const auto step = static_cast<int>(std::lround((one.quarter - barStart) / grid.quarters()));
			auto &here = strokes[static_cast<std::size_t>((step % count + count) % count)];
			found += here == 0.0f ? 1 : 0;
			here = std::max(here, one.strength);
		});
		return found;
	}

	// The accents carry, on the beats; the others answer; the softest fill.
	void LiveEntry::take(const Heard &strokes, const StrokeParts &parts, GrooveSheet &base) const
	{
		const float loudest = std::max(1.0e-3f, *std::max_element(strokes.begin(), strokes.end()));
		const int apart = std::max(1, static_cast<int>(std::ceil(0.5 * groove::HAND_SECONDS / std::max(1.0e-6, seconds) - 1.0e-6)));
		bool other = false;
		base.add({0.0, parts.deep(), 1.0f, 0.0}); // where it leads
		for (int i = apart, last = 0; i < grid.barSteps(); ++i)
		{
			const float strong = strokes[static_cast<std::size_t>(i)] / loudest;
			if (strong <= 0.0f || i - last < apart)
				continue;
			last = i;
			const bool accent = strong >= live::ACCENT, onBeat = grid.strength(i) < 2;
			const int key = accent && onBeat ? parts.deep() : accent || onBeat ? parts.open() : parts.light(other = !other);
			base.add({static_cast<double>(i), key, strong, live::FIGURE * (1.0 - strong)});
		}
	}

	void LiveEntry::plan(const FeelFigure &heard, double barStart, double now, double energy, const StrokeSpot *spots, int count, LivePlan &found) const
	{
		found.count = 0;
		Heard strokes{};
		bool any = false;
		heard.between(0.0, now, [&any](const FigureStroke &) { any = true; });
		if (count <= 0 || !any)
			return;
		const StrokeParts parts(spots, count, chance);
		GrooveSheet base;
		if (listen(heard, barStart, now, strokes) >= live::LEAST_FIGURE)
			take(strokes, parts, base);
		else // long notes, a slow introduction: a pulse of his own
			Groove(grid, parts, chance).base(base);
		auto all = base;
		Ornaments(grid, parts, seconds, chance).around(base, all);

		const double end = grid.barSteps(), from = (now - barStart) / grid.quarters(), reach = live::ENTRY_FROM + live::ENTRY_SPAN * energy;
		for (const auto &one : all)
			if (one.at > from + live::LEAST && one.at < end && one.rank <= reach)
			{
				const double way = (one.at - from) / std::max(1.0, end - from);
				found.add({one.at, one.at + live::SHARE, one.key / MIDI_KEY_COUNT, one.key % MIDI_KEY_COUNT, static_cast<float>(live::ENTRY_LEVEL * (live::ENTRY_SOFT + (1.0 - live::ENTRY_SOFT) * way)) * std::max(live::FAINTEST, one.velocity), one.rank});
			}
		std::sort(found.begin(), found.end(), [](const LiveStroke &a, const LiveStroke &b) { return a.at < b.at; });
		for (int i = 0; i + 1 < found.count; ++i)
			found[i].until = std::max(found[i].at + live::LEAST, std::min(found[i].until, found[i + 1].at - live::APART));
		found.add({end, end + live::SHARE, parts.deep() / MIDI_KEY_COUNT, parts.deep() % MIDI_KEY_COUNT, static_cast<float>(live::ENTRY_LEVEL), 0.0});
	}
}
