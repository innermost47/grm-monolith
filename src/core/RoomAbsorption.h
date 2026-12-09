// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/RoomGeometry.h"
#include "models/BandAbsorption.hpp"
#include "models/RoomFinish.hpp"

namespace instrument
{
	// A room's mean absorption coefficient per band, the one Sabine's formula takes: the equivalent absorption area
	// sum(S_i alpha_i) over the total surface (Kuttruff, Room Acoustics). The furnishing covers a share of the floor
	// and absorbs there in place of the floor's material.
	class RoomAbsorption
	{
	public:
		static void mean(const RoomGeometry &geometry, const RoomFinish &finish, BandAbsorption &out);
	};
}
