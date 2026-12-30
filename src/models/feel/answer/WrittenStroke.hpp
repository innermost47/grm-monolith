// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	// A note of the score, on steps or in a roll, as those who play round it see it.
	struct WrittenStroke
	{
		double at = 0.0, end = 0.0; // steps
		int module = 0, key = 0;
		float velocity = 0.0f;
		bool placed = false; // a hand may put it beside its place: it was written on the grid, and starts by itself
		bool chord = false; // see HandedStroke
		int asked = 0;		// the key its track asks for
		float contact = static_cast<float>(SEQ_ARTICULATION_INHERIT);
		double landing = 0.0; // where on its head, 0 to 1
		float leaned = 0.0f;  // the force that the figure of another musician gave it the last time, 0 for its own (FeelMirror)
	};

	struct WrittenSheet
	{
		std::array<WrittenStroke, 2 * SEQ_CAPACITY> strokes{};
		int count = 0;

		void add(const WrittenStroke &one)
		{
			if (count < static_cast<int>(strokes.size()))
				strokes[static_cast<std::size_t>(count++)] = one;
		}
		auto begin() { return strokes.begin(); }
		auto end() { return strokes.begin() + count; }
		auto begin() const { return strokes.begin(); }
		auto end() const { return strokes.begin() + count; }
	};
}
