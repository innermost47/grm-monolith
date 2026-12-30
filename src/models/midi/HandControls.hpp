// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	// What the hand does beside the keys, for one module: each may have a keyboard of its own.
	struct HandControls
	{
		double wheel = 0.0;	   // -1 at the bottom of the pitch wheel, 1 at its top
		double vibrato = 0.0;  // 0 to 1, the modulation wheel
		double pressure = 0.0; // 0 to 1, aftertouch
	};
	using Hands = std::array<HandControls, NUM_MODULES>;
	using PedalLifts = std::array<double, NUM_MODULES>; // of the sustain pedal, 0 up to 1 down
}
