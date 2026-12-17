// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/RoomKeyPath.hpp"

namespace instrument
{
	struct RoomKeyMap
	{
		bool enabled = false;
		double depth = 0.0;
		double phaseDegrees = 0.0;
		RoomKeyPath paths[NUM_MODULES][ROOM_KEY_INTERVALS + 1];
	};
}
