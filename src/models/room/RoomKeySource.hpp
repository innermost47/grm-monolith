// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/room/OnePoleLowpass.h"
#include "models/room/RoomKeyPath.hpp"

namespace instrument
{
	struct RoomKeySource
	{
		RoomKeyPath current, target;
		OnePoleLowpass left, right, air[ROOM_IMAGE_SOURCES];
		double note = -1.0;
		int remaining = 0;
		bool refresh = true;
	};
}
