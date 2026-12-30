// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstdint>
#include <optional>
#include <utility>

namespace instrument
{
	// How a take is looked at in its editor, in frames of its whole length, what is cut out included.
	struct TakeSight
	{
		std::int64_t from = 0, to = 0; // what is in sight
		std::optional<std::pair<std::int64_t, std::int64_t>> chosen;
		std::int64_t playhead = 0; // where it starts from; while it plays, the player knows
		bool loops = false, original = false;
		std::int64_t span() const { return to - from; }
	};
}
