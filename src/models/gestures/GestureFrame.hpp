// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <bitset>
#include "models/gestures/LfoTarget.hpp"

namespace instrument
{
	// The gestures of one module at one moment: the travel (0 to 1) of every knob a phrase is moving.
	struct GestureFrame
	{
		std::array<float, LfoRateBase> travel{};
		std::bitset<LfoRateBase> moved;
		void set(int target, float value)
		{
			travel[static_cast<std::size_t>(target)] = value;
			moved.set(static_cast<std::size_t>(target));
		}
	};
}
