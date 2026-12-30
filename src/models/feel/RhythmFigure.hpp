// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>

namespace instrument
{
	// A rhythm that comes back: how firm each of its places is, 0 where nothing falls. Its cells hold sixteenths and three for two alike.
	struct RhythmFigure
	{
		static constexpr int PER_QUARTER = 12, MOST = 16 * PER_QUARTER;
		int cells = 0; // before it comes back, 0 for none
		std::array<float, MOST> force{};

		int place(long long cell) const { return static_cast<int>((cell % cells + cells) % cells); }
		float at(long long cell) const { return cells > 0 ? force[static_cast<std::size_t>(place(cell))] : 0.0f; }
	};
}
