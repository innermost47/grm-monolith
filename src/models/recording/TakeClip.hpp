// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstdint>

namespace instrument
{
	// A stretch of a take, in frames, and what is done of it. What is cut out stays in sight and can come back.
	struct TakeClip
	{
		std::int64_t from = 0, to = 0;
		bool cut = false, silent = false, pasted = false;
		std::int64_t length() const { return to - from; }
		bool alike(const TakeClip &other) const { return cut == other.cut && silent == other.silent && pasted == other.pasted; }
		bool operator==(const TakeClip &other) const { return from == other.from && to == other.to && alike(other); }
	};
}
