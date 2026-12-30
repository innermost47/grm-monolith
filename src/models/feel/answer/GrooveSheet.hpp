// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/engine/CoreConstants.hpp"
#include "models/feel/answer/GrooveStroke.hpp"

namespace instrument
{
	// The strokes of a loop, on the stack: the audio thread writes some too.
	struct GrooveSheet
	{
		std::array<GrooveStroke, 2 * SEQ_CAPACITY> strokes{};
		int count = 0;

		void add(const GrooveStroke &one)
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
