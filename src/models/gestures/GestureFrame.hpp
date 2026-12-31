// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "models/rolls/PhraseLanes.hpp"

namespace instrument
{
	// The gestures of one module at one moment: the travel (0 to 1) of every lane a phrase is moving.
	struct GestureFrame
	{
		std::array<float, PHRASE_LANES> travel{};
		PhraseLanes moved;
		void set(int target, float value)
		{
			travel[static_cast<std::size_t>(target)] = value;
			moved.set(static_cast<std::size_t>(target));
		}
	};
}
