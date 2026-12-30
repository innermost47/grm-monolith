// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/dice/SeededChance.hpp"
#include "core/feel/answer/LiveConstants.hpp"
#include "models/feel/answer/StrokeSpot.hpp"

namespace instrument
{
	// The few strokes of a drum that a rhythm is made of: what carries it, what answers, what fills. A drummer keeps to them, so that the
	// ear knows the rhythm again.
	class StrokeParts
	{
	public:
		static constexpr int MOST = 64; // spots, of all the heads of one musician
		StrokeParts(const StrokeSpot *spots, int count, const SeededChance &chance);

		int deep() const { return key(deepest); }
		int open() const { return key(middle); }
		int light(bool other) const { return key(lights[other ? 1 : 0]); }
		// The accents carry, on the beats; the others answer; the softest fill, one hand after the other. strong: against the loudest, 0 to 1.
		int of(double strong, bool onBeat, bool &other) const
		{
			const bool accent = strong >= live::ACCENT;
			return accent && onBeat ? deep() : accent || onBeat ? open() : light(other = !other);
		}
		double ringOf(int key) const; // seconds

	private:
		int key(int index) const { return count > 0 ? sorted[static_cast<std::size_t>(index)].key : 0; }
		int nearest(double way, std::uint64_t but, double rings) const; // from the deepest, 0, to the lightest, 1; `but`: one bit each, forgotten when nothing else is left; `rings`: how much one that rings is preferred
		int across(int from) const; // the driest stroke, far from this one (below 0: every one of them rings, or how long is not known)
		double longest() const;		// ring, in seconds
		std::array<StrokeSpot, MOST> sorted{};
		int count = 0, deepest = 0, middle = 0;
		std::array<int, 2> lights{};
	};
}
