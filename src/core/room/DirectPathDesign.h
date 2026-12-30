// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include "core/engine/CoreConstants.hpp"
#include "core/room/RoomGeometry.h"
#include "models/room/RoomConfig.hpp"
#include "models/room/RoomStands.hpp"

namespace instrument
{
	// Each module's direct sound, from where it stands: it arrives r/c later, spread over a sphere (1/r, the
	// reverberant level of Hopkins-Stryker being set against 1/r^2) and through what the air takes along r
	// (ISO 9613-1). Runs on the solver thread.
	class DirectPathDesign
	{
	public:
		// A module's pan as the direction it stands in: radians, 0 straight ahead, positive to the right.
		static double movingPan(double pan, double amount) { return std::clamp(pan + amount * LFO_PAN_DEPTH, -1.0, 1.0); }
		static double movingDistance(double metres, double amount) { return std::clamp(metres * (1.0 + amount * LFO_RATIO_DEPTH), ROOM_SOURCE_DISTANCE_MIN, ROOM_SOURCE_DISTANCE_MAX); }
		static double azimuth(double pan);
		// The pan a direction is heard at: its azimuth, folded from behind to the front (a pan has no depth).
		static double pan(double azimuth);
		// The distance a module plays at: the one asked for, held inside the room in the direction of its pan.
		static double distance(const RoomGeometry &geometry, double askedDistance, double pan);
		static void design(const RoomGeometry &geometry, const RoomStands &stands, double sampleRate, RoomConfig &room);
		// What a direct path's delay must hold at this sample rate: the farthest a source may stand.
		static int capacity(double sampleRate);
	};
}
