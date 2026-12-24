// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <tuple>

// What a range shows (ParamRange), 0 to 1.
struct RangeView
{
	double low = 0.0, high = 0.0, now = -1.0; // below 0, nothing moves between them
	bool lowAsks = false, highAsks = false;	  // for its controller

	bool operator!=(const RangeView &other) const { return std::tie(low, high, now, lowAsks, highAsks) != std::tie(other.low, other.high, other.now, other.lowAsks, other.highAsks); }
};
