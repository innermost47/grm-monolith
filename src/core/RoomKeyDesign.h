// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/RoomGeometry.h"
#include "models/RoomKeyMap.hpp"

namespace instrument
{
	class RoomKeyDesign
	{
	public:
		static double proximity(int module, double note);
		static double position(int module, double note, double depth)
		{
			return depth * (1.0 - proximity(module, note));
		}
		static void design(const RoomGeometry &geometry, const double (&pans)[NUM_MODULES], double sampleRate, RoomKeyMap &map);
		static void interpolate(const RoomKeyMap &map, int module, double position, RoomKeyPath &out);
		static void blend(const RoomKeyPath &a, const RoomKeyPath &b, double fraction, RoomKeyPath &out);
	};
}
