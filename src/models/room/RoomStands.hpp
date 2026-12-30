// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/modules/PlaceConstants.hpp"

namespace instrument
{
	// Where every instrument stands before the listener, for whoever designs their paths: the first `count` spots.
	struct RoomStands
	{
		struct Spot
		{
			double pan = 0.0;
			double distance = ROOM_SOURCE_DISTANCE_DEFAULT; // m, asked
		};
		std::array<Spot, place::SPOTS> at{};
		int count = NUM_MODULES;
	};
}
