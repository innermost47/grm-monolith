// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/room/RoomSurface.hpp"

namespace instrument
{
	// What a room is built and furnished with: a SurfaceMaterialId per surface and the share of the floor that the
	// furnishing covers.
	struct RoomFinish
	{
		int material[ROOM_SURFACE_COUNT] = {};
		double furnishedShare = 0.0;
	};
}
