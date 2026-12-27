// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstdint>

namespace instrument
{
	struct MidiPulse
	{
		static constexpr int PER_QUARTER = 24, PER_SIXTEENTH = PER_QUARTER / 4;
		double milliseconds = 0.0;
		std::int64_t tick = -1; // negative for Stop
	};
}
