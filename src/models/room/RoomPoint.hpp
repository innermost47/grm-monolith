// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// A point in the room, in metres from its left wall (x, across its width), its back wall (y, along its depth,
	// the way the listener faces) and its floor (z).
	struct RoomPoint
	{
		double x = 0.0;
		double y = 0.0;
		double z = 0.0;
	};
}
