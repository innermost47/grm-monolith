// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/CoreConstants.hpp"

namespace instrument
{
	// A note of the score, on steps or in a roll, as those who play round it see it.
	struct WrittenStroke
	{
		double at = 0.0, end = 0.0; // steps
		int module = 0, key = 0;
		float velocity = 0.0f;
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
