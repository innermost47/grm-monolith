// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstdint>

namespace instrument
{
	// The bars a take was played on. None when nothing was playing, and not steady when they changed on the way.
	struct TakeTempo
	{
		double bpm = 0.0, barQuarters = 4.0;
		std::int64_t origin = 0; // the frame where its first bar begins, before the take when it started inside a bar
		bool steady = true;

		bool known() const { return bpm > 0.0; }
		double barFrames(double rate) const { return known() ? rate * 60.0 / bpm * barQuarters : 0.0; }
	};
}
