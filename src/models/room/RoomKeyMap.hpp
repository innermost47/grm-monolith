// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/room/RoomKeyPath.hpp"
#include "models/room/RoomKeyShape.hpp"

namespace instrument
{
	struct RoomKeyMap
	{
		bool enabled = false;
		double depth = 0.0;
		RoomKeyShape shapes[NUM_MODULES];
		RoomKeyPath paths[NUM_MODULES][ROOM_KEY_INTERVALS + 1];
		unsigned moving = 0;
		double reference[NUM_MODULES]{}; // distance knob, metres
	};
}
