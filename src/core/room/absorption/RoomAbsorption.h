// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/room/RoomGeometry.h"
#include "models/room/BandAbsorption.hpp"
#include "models/room/RoomFinish.hpp"
#include "models/room/RoomSurface.hpp"

namespace instrument
{
	// What a room's surfaces absorb per band. The furnishing covers a share of the floor and absorbs there in place
	// of the floor's material.
	class RoomAbsorption
	{
	public:
		using SurfaceAbsorption = BandAbsorption[ROOM_SURFACE_COUNT];

		// Each kind of surface's absorption coefficient, the floor's averaged over its furnished share: what an early
		// reflection from it loses.
		static void surfaces(const RoomFinish &finish, SurfaceAbsorption &out);
		// The mean absorption coefficient Sabine's formula takes: the equivalent absorption area sum(S_i alpha_i)
		// over the total surface (Kuttruff, Room Acoustics).
		static void mean(const RoomGeometry &geometry, const SurfaceAbsorption &surfaceAlpha, BandAbsorption &out);
		static void mean(const RoomGeometry &geometry, const RoomFinish &finish, BandAbsorption &out);
	};
}
