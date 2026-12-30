// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"
#include "models/room/ImageTap.hpp"

namespace instrument
{
	struct RoomKeyPath
	{
		double length = 0.0, gain = 0.0, pole = 0.0;
		ImageTap images[ROOM_IMAGE_SOURCES];
	};
}
