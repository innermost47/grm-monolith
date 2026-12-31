// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstdint>

namespace instrument
{
	// A place on the map of the vowels: across from the front of the mouth to its back, down from a closed mouth to an open one, 0 to 255.
	struct VowelSpot
	{
		std::uint8_t across = 128, down = 128;
		bool operator==(const VowelSpot &o) const { return across == o.across && down == o.down; }
	};
}
